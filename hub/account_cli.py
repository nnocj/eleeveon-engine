"""Explicit interactive native account commands. Never print access or offline tickets."""
import json

def run(root, action, value=None, confirmed=False, *, auth=None, licensing=None, emit=print):
    if auth is None or licensing is None:
        from . import accounts, licences
        auth=auth or accounts
        licensing=licensing or licences
    if action not in ('list','activate','revoke','sign-out'):
        raise ValueError('Unknown account action')
    store=licensing.Store(root)
    if action=='sign-out':
        if not confirmed: raise ValueError('Use --yes to clear local account and offline licences')
        store.sign_out()
        emit('Local account and offline tickets cleared. Installed applications and saved data retained.')
        return
    if action=='activate' and value not in licensing.PRODUCTS:
        raise ValueError('Unknown licensable product')
    if action=='revoke':
        if not confirmed: raise ValueError('Use --yes to confirm device revocation')
        value=licensing.canonical_uuid(value)
    key=licensing.key()
    if not key: raise ValueError('Publisher licensing is not configured')
    session=auth.sign_in(auth.config())
    if action=='list':
        data=store.list_online(session)
        # Whitelist known display fields; never print opaque API responses or tokens.
        devices=data.get('devices')
        if not isinstance(devices,list): raise ValueError('Invalid device list')
        safe=[]
        for row in devices:
            if not isinstance(row,dict): raise ValueError('Invalid device record')
            ident=licensing.canonical_uuid(row.get('installationId'))
            platform=row.get('platform')
            if platform not in ('windows','linux','macos','android','ios'): raise ValueError('Invalid platform')
            safe.append({'installationId':ident,'platform':platform,'revoked':bool(row.get('revokedAt')) or row.get('revoked') is True})
        emit(json.dumps({'devices':safe},indent=2))
    elif action=='activate':
        ticket=store.activate(value,key,session)
        emit('Preview licence activated: '+value+'; expires at Unix time '+str(ticket['expiresAt']))
    else:
        store.revoke(value,session)
        emit('Installation revocation requested successfully. Offline tickets on other devices may remain valid until expiry.')
