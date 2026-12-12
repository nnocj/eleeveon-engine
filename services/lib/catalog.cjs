'use strict';
const BUILTIN = Object.freeze([
  {id:'eleeveon.worlds', name:'Eleeveon Worlds', division:'applications', kind:'native', description:'Explore Zevotu and future universes.'},
  {id:'eleeveon.schools', name:'Eleeveon Schools', division:'applications', kind:'pwa', description:'School assessment and administration.', url:'https://schools.eleeveon.com/'},
  {id:'eleeveon.studio', name:'Eleeveon Studio', division:'studio', kind:'native', description:'Create and publish applications.'},
  {id:'eleeveon.engine', name:'Eleeveon Engine', division:'engine', kind:'native', description:'Independent development SDK.'},
  {id:'eleeveon.learn', name:'Eleeveon Learn', division:'applications', kind:'planned', description:'Learning platform — not yet released.'}
].map(Object.freeze));
const MAX_CATALOG_BYTES = 1024*1024;
const MAX_RELEASES = 500;
function assert(ok, msg) { if (!ok) throw new Error(msg); }
function text(v,max) { return typeof v==='string' && v.trim().length>0 && v.length<=max && !/[\x00-\x1f\x7f]/.test(v); }
function https(v) {
  assert(typeof v==='string' && v.length<=2048 && /^https:\/\//.test(v) && !/[\x00-\x20\x7f\\#]/.test(v),'Invalid HTTPS URL');
  const u=new URL(v);
  assert(u.protocol==='https:' && u.hostname && !u.username && !u.password && !u.port,'Invalid HTTPS URL');
}
function validateCatalog(d) {
  assert(d && d.schemaVersion===1 && Array.isArray(d.releases) && d.releases.length<=MAX_RELEASES,'Invalid publisher catalog');
  const keys=new Set();
  const releases=d.releases.map(r=>{
    assert(r && typeof r==='object' && !Array.isArray(r),'Invalid release');
    const android=r.platform==='android';
    const fields=['id','name','division','version','platform','architecture','url','sha256','bytes',...(android?['packageName','minApi']:[])];
    assert(Object.keys(r).length===fields.length && fields.every(k=>Object.hasOwn(r,k)),'Invalid release fields');
    assert(typeof r.id==='string' && r.id.length<=160 && /^[a-z][a-z0-9-]*(?:\.[a-z][a-z0-9-]*)+$/.test(r.id) && !r.id.endsWith('.previous') && r.id!=='eleeveon.hub','Invalid release ID');
    assert(text(r.name,120)&&text(r.version,120),'Invalid release name/version');
    assert(['applications','studio','engine'].includes(r.division) && ['windows','linux','macos','android'].includes(r.platform) && (android?['x86_64','arm64','armv7']:['x86_64','arm64']).includes(r.architecture),'Invalid target');
    const product=BUILTIN.find(p=>p.id===r.id);
    assert(!product || (product.kind==='native' && product.division===r.division),'Release conflicts with built-in product');
    if(android) assert(r.id==='eleeveon.worlds' && r.division==='applications' && r.packageName==='com.eleeveon.worlds.zevotu' && Number.isInteger(r.minApi) && r.minApi>=26 && r.minApi<=1000,'Invalid Android identity');
    https(r.url);
    assert(typeof r.sha256==='string' && /^[0-9a-f]{64}$/.test(r.sha256),'Invalid SHA-256');
    assert(Number.isSafeInteger(r.bytes) && r.bytes>0 && r.bytes<=(android?2:8)*1024**3,'Invalid size');
    const key=JSON.stringify([r.id,r.version,r.platform,r.architecture]);
    assert(!keys.has(key),'Duplicate release target'); keys.add(key);
    return Object.fromEntries(fields.map(k=>[k,r[k]]));
  });
  const out={schemaVersion:1,releases};
  assert(Buffer.byteLength(JSON.stringify(out))<=MAX_CATALOG_BYTES,'Catalog exceeds client limit');
  return out;
}
function releaseRecord(r) {
  assert(r.product && r.product.visible && r.product.kind==='native' && r.state==='published','Release not public');
  const {product,version,platform,architecture,url,sha256}=r;
  return {id:product.id,name:product.name,division:product.division,version,platform,architecture,url,sha256,bytes:Number(r.bytes),...(platform==='android'?{packageName:r.packageName,minApi:r.minApi}:{})};
}
function publicCatalog(rows,enabled) { return validateCatalog({schemaVersion:1,releases:enabled?rows.map(releaseRecord):[]}); }
function configuration(env) {
  const host=env.HOST||'127.0.0.1';
  const port=Number(env.PORT||4100);
  assert(Number.isInteger(port)&&port>=1&&port<=65535,'Invalid PORT');
  assert(['true','false',undefined].includes(env.ENABLE_UNSIGNED_PREVIEW_CATALOG),'Invalid preview flag');
  assert(typeof env.DATABASE_URL==='string' && /^postgres(?:ql)?:\/\//.test(env.DATABASE_URL) && !env.DATABASE_URL.includes('CHANGE_ME'),'Configure DATABASE_URL in .env');
  return {host,port,preview:env.ENABLE_UNSIGNED_PREVIEW_CATALOG==='true'};
}
module.exports={BUILTIN,MAX_CATALOG_BYTES,MAX_RELEASES,validateCatalog,publicCatalog,configuration};
