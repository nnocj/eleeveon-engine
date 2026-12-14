"""Persistent Hub sessions. Windows current-user DPAPI; never save access tokens."""
from contextlib import contextmanager
import ctypes as c
from ctypes import wintypes as w
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile
import time
import uuid
from urllib.error import HTTPError
from urllib.parse import urlencode
from urllib.request import Request, build_opener
from . import accounts

class InvalidSession(ValueError):
    pass

class Unavailable(ValueError):
    pass

class Blob(c.Structure):
    _fields_ = [('cbData', w.DWORD), ('pbData', c.POINTER(c.c_ubyte))]

def dpapi(data, encrypt):
    if sys.platform != 'win32':
        raise OSError('Secure persistent sessions require Windows.')
    buffer = (c.c_ubyte * len(data)).from_buffer_copy(data)
    source = Blob(len(data), c.cast(buffer, c.POINTER(c.c_ubyte)))
    dest = Blob()
    crypto = c.WinDLL('crypt32', use_last_error=True)
    kernel = c.WinDLL('kernel32', use_last_error=True)
    free = kernel.LocalFree
    free.argtypes = [c.c_void_p]
    free.restype = c.c_void_p
    function = crypto.CryptProtectData if encrypt else crypto.CryptUnprotectData
    function.argtypes = [c.POINTER(Blob), w.LPCWSTR if encrypt else c.c_void_p,
                         c.POINTER(Blob), c.c_void_p, c.c_void_p, w.DWORD, c.POINTER(Blob)]
    function.restype = w.BOOL
    try:
        if not function(c.byref(source), None, None, None, None, 1, c.byref(dest)):
            raise OSError('Windows could not protect or unlock the saved session.')
        return c.string_at(dest.pbData, dest.cbData)
    finally:
        if dest.pbData:
            c.memset(dest.pbData, 0, dest.cbData)
            free(c.cast(dest.pbData, c.c_void_p))
        c.memset(buffer, 0, len(data))

def token_ok(value, limit=32000):
    return isinstance(value, str) and 0 < len(value) <= limit and all(33 <= ord(x) <= 126 for x in value)

def post(url, values, *, bearer=None, empty=False):
    headers = {'Accept':'application/json', 'Content-Type':'application/x-www-form-urlencoded'}
    data = urlencode(values).encode()
    if bearer is not None:
        headers.update({'Content-Type':'application/json', 'Authorization':'Bearer '+bearer})
        data = b'{}'
    request = Request(url, data=data, headers=headers, method='POST')
    try:
        with build_opener(accounts.NoRedirect()).open(request, timeout=30) as response:
            if empty:
                return None
            raw = response.read(65537)
            if len(raw) > 65536:
                raise Unavailable('Oversized account response.')
            result = json.loads(raw)
            if not isinstance(result, dict):
                raise Unavailable('Invalid account response.')
            return result
    except HTTPError as error:
        if error.code == 400 and bearer is None and not empty:
            try:
                payload = json.loads(error.read(8192))
            except (ValueError, OSError):
                payload = {}
            if isinstance(payload, dict) and payload.get('error') == 'invalid_grant':
                raise InvalidSession('Saved sign-in expired or was revoked.') from None
        if bearer is not None and error.code == 401:
            raise InvalidSession('Central account session was rejected.') from None
        raise Unavailable('Account service unavailable. Try again later.') from None
    except (OSError, ValueError):
        raise Unavailable('Account service unavailable. Check connectivity.') from None

class Store:
    """One GUI session owner per managed root; lock is held until process exits."""
    def __init__(self, root):
        if sys.platform != 'win32':
            raise OSError('Persistent sessions are currently Windows only.')
        import msvcrt
        base = os.environ.get('LOCALAPPDATA')
        if not base:
            raise OSError('Windows local application data is unavailable.')
        key = hashlib.sha256(os.path.normcase(str(Path(root).resolve())).encode()).hexdigest()[:32]
        directory = Path(base) / 'Eleeveon' / 'AccountSessions' / key
        directory.mkdir(parents=True, exist_ok=True)
        self.path = directory / 'session.dpapi'
        self.lock = open(directory / 'session.lock', 'a+b')
        try:
            self.lock.seek(0, 2)
            if self.lock.tell() == 0:
                self.lock.write(b'\0')
                self.lock.flush()
            self.lock.seek(0)
            msvcrt.locking(self.lock.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError:
            self.lock.close()
            raise OSError('Another Hub instance is managing this account. Close it first.') from None

    def close(self):
        if not self.lock.closed:
            self.lock.close()

    def exists(self):
        return self.path.is_file()

    def clear(self):
        self.path.unlink(missing_ok=True)

    def save(self, cfg, account_id, refresh):
        if not token_ok(refresh):
            raise ValueError('Identity provider did not issue a usable refresh token.')
        payload = json.dumps({'version':1, 'issuer':cfg.issuer, 'api':cfg.api,
                              'client':accounts.CLIENT, 'account':str(uuid.UUID(account_id)),
                              'refresh':refresh}, separators=(',',':')).encode()
        sealed = dpapi(payload, True)
        fd, temp = tempfile.mkstemp(prefix='session-', suffix='.dpapi', dir=self.path.parent)
        try:
            with os.fdopen(fd, 'wb') as out:
                out.write(sealed)
                out.flush()
                os.fsync(out.fileno())
            os.replace(temp, self.path)
        finally:
            if os.path.exists(temp):
                os.unlink(temp)

    def load(self, cfg):
        if not self.exists():
            return None
        if self.path.stat().st_size > 131072:
            raise InvalidSession('Saved sign-in is invalid.')
        try:
            data = json.loads(dpapi(self.path.read_bytes(), False))
            if (not isinstance(data,dict) or data.get('version') != 1 or
                data.get('issuer') != cfg.issuer or data.get('api') != cfg.api or
                data.get('client') != accounts.CLIENT or not token_ok(data.get('refresh'))):
                raise ValueError()
            return str(uuid.UUID(data['account'])), data['refresh']
        except (OSError, ValueError, TypeError, KeyError):
            raise InvalidSession('Saved sign-in cannot be opened for this configuration.') from None

    def remember(self, cfg, session):
        self.save(cfg, session.account_id, session.refresh_token)

    def renew(self, cfg):
        saved = self.load(cfg)
        if saved is None:
            return None
        account_id, refresh = saved
        started = time.monotonic()
        data = post(cfg.issuer+'/protocol/openid-connect/token',
                    {'grant_type':'refresh_token','client_id':accounts.CLIENT,'refresh_token':refresh})
        access = data.get('access_token')
        replacement = data.get('refresh_token', refresh)
        expiry = data.get('expires_in')
        if (str(data.get('token_type','')).lower() != 'bearer' or
            not token_ok(access,16000) or not token_ok(replacement) or
            type(expiry) is not int or not 1 <= expiry <= 86400):
            raise InvalidSession('Identity provider returned an invalid session.')
        # A rotated credential must be committed before the second network request.
        self.save(cfg, account_id, replacement)
        result = post(cfg.api+'/v1/account/session', {}, bearer=access)
        try:
            actual = str(uuid.UUID(result['accountId']))
            if result.get('schemaVersion') != 1 or actual != account_id:
                raise ValueError()
        except (ValueError, KeyError, TypeError):
            raise InvalidSession('Renewed identity did not match the saved account.') from None
        expires = started + expiry
        if time.monotonic() >= expires:
            raise Unavailable('Session expired while contacting the account service.')
        return accounts.Session(actual, access, expires, accounts.display_profile(result.get('profile')), replacement)

    def logout(self, cfg, session=None):
        """Clear local credentials first; best-effort centralized logout online."""
        refresh = None
        try:
            saved = self.load(cfg) if cfg else None
            if saved:
                refresh = saved[1]
        except InvalidSession:
            pass
        if not refresh and session is not None:
            refresh = session.refresh_token
        self.clear()  # a failed delete must not be reported as successful logout
        if not cfg or not token_ok(refresh):
            return False
        try:
            post(cfg.issuer+'/protocol/openid-connect/logout',
                 {'client_id':accounts.CLIENT, 'refresh_token':refresh}, empty=True)
            return True
        except (Unavailable, InvalidSession):
            # Standard token revocation is a fallback, not proof of SSO logout.
            try:
                post(cfg.issuer+'/protocol/openid-connect/revoke',
                     {'client_id':accounts.CLIENT, 'token':refresh,
                      'token_type_hint':'refresh_token'}, empty=True)
            except (Unavailable, InvalidSession):
                pass
            return False
