"""One product per ID in GUI, retaining every explicit install candidate."""
from .core import visible_rows
from scripts import package_app as packages

NAVIGATION = (('discover','Discover'),('applications','Applications'),('library','Library'),('studio','Studio'),('engine','Engine'))

def product_rows(snapshot, section, search=''):
    # Search across all versions, then show the complete record for matching products.
    division = 'hub' if section in ('discover','library') else section
    snapshot=dict(snapshot,available=list(snapshot['available']))
    publisher=snapshot.get('publisher',{})
    installed_by_id={r['id']:r for r in snapshot['installed']}
    for release in publisher.get('releases',[]):
        compatible=(release['platform'],release['architecture'])==packages.host()
        old=installed_by_id.get(release['id'])
        status='incompatible' if not compatible else 'available' if not old else 'installed_version' if old['version']==release['version'] else 'different_version'
        snapshot['available'].append(dict(release,path=release['url'],compatible=compatible,status=status,remote=release))
    matches = {r['id'] for r in visible_rows(snapshot,division,search)}
    groups = {}
    for row in visible_rows(snapshot,division,''):
        if row['id'] in matches and row['id'] != 'eleeveon.hub':
            groups.setdefault(row['id'],[]).append(row)
    output=[]
    for app_id, rows in groups.items():
        installed=next((r for r in rows if r['kind']=='installed'),None)
        if section=='library' and installed is None: continue
        candidates=sorted((r for r in rows if r['kind']=='available' and r['compatible']),key=lambda r:(r['version'],r['path']))
        base=installed or (candidates[0] if candidates else rows[0])
        item=dict(base,candidates=candidates,installed=installed)
        if installed:
            item['label']='Installed' if installed['compatible'] else 'Installed / unsupported'
            if any(r['version']!=installed['version'] for r in candidates): item['label'] += ' • other version'
        elif not candidates: item['label']='Unsupported device'
        elif len(candidates)>1: item['label']='Choose package'
        else: item['label']='Available to download' if candidates[0].get('remote') else 'Available locally'
        output.append(item)
    ids={r['id'] for r in output}
    for product in snapshot.get('products',[]):
        if product['id'] in ids or (division!='hub' and product['division']!=division): continue
        kind=product['kind']; saved=product['id'] in publisher.get('saved',[])
        if section=='library' and not (kind=='pwa' and saved): continue
        if search.strip().casefold() not in (' '.join(str(v) for v in product.values())).casefold(): continue
        if kind=='native' and product['id'] in installed_by_id: continue
        if kind=='native' and any(r['id']==product['id'] for r in snapshot['available']): continue
        label={'pwa':'Saved web app' if saved else 'Web app / PWA','native':'No package available','planned':'Coming soon'}[kind]
        output.append(dict(product,version='—',platform='Browser' if kind=='pwa' else '—',architecture='',compatible=kind=='pwa',path=product.get('url',''),metadata={'description':product['description']},label=label,candidates=[],installed=None,saved=saved))
    return sorted(output,key=lambda r:(r['name'].casefold(),r['id']))
