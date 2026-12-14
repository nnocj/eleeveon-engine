"""Read-only central library; no local ownership inference or persisted credentials."""
from . import persistent

PRODUCTS = ('eleeveon.worlds', 'eleeveon.studio', 'eleeveon.engine')
NAMES = dict(zip(PRODUCTS, ('Eleeveon Worlds', 'Eleeveon Studio', 'Eleeveon Engine SDK')))
LABELS = {'granted': 'Entitlement recorded', 'revoked': 'Revoked', 'not-granted': 'Not acquired'}
ICONS = dict(zip(PRODUCTS, ('worlds', 'studio', 'engine')))


def validate(value):
    if not isinstance(value, dict) or set(value) != {'schemaVersion', 'products', 'activeDevices', 'revokedDevices', 'commerce'}:
        raise ValueError('Central library is unavailable or returned an unsupported response.')
    if type(value['schemaVersion']) is not int or value['schemaVersion'] != 1 or value['commerce'] != 'unavailable':
        raise ValueError('Unsupported library version.')
    rows = value['products']
    if not isinstance(rows, list) or len(rows) != len(PRODUCTS):
        raise ValueError('Invalid central product records.')
    for product, row in zip(PRODUCTS, rows):
        if (not isinstance(row, dict) or set(row) != {'productId', 'status'} or row['productId'] != product
                or not isinstance(row['status'], str) or row['status'] not in LABELS):
            raise ValueError('Invalid central product record.')
    for field in ('activeDevices', 'revokedDevices'):
        if type(value[field]) is not int or not 0 <= value[field] <= 2147483647:
            raise ValueError('Invalid installation count.')
    return value


def fetch(cfg, session):
    if cfg is None or session is None or not session.active():
        raise ValueError('Sign in to a verified Eleeveon account first.')
    data = persistent.post(cfg.api + '/v1/account/session', {}, bearer=session.access_token)
    if type(data.get('schemaVersion')) is not int or data['schemaVersion'] != 1 or data.get('accountId') != session.account_id:
        raise ValueError('Central library account did not match the signed-in account.')
    if not session.active():
        raise ValueError('Account session expired while loading the library. Reconnect and retry.')
    return validate(data.get('library'))
