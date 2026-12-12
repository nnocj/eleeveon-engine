// Run after starting the migrated and seeded service. No data writes.
const assert=require('node:assert/strict');
const {validateCatalog,BUILTIN}=require('../lib/catalog.cjs');
(async()=>{
  const base=process.env.SMOKE_BASE_URL||'http://127.0.0.1:4100';
  async function get(path){const r=await fetch(base+path,{signal:AbortSignal.timeout(5000)});assert.equal(r.status,200,path);return r.json();}
  assert.equal((await get('/health')).status,'ok');
  assert.equal((await get('/health/ready')).status,'ready');
  const products=await get('/v1/products');
  assert.equal(products.schemaVersion,1);
  for(const p of BUILTIN)assert.ok(products.products.some(x=>x.id===p.id));
  assert.equal((await get('/v1/products/eleeveon.schools')).url,'https://schools.eleeveon.com/');
  validateCatalog(await get('/v1/catalog'));
  assert.equal((await fetch(base+'/v1/products/nonexistent.item')).status,404);
  assert.equal((await fetch(base+'/v1/catalog',{method:'POST',headers:{'content-type':'application/json'},body:'{}'})).status,404);
  console.log('Services HTTP smoke checks passed.');
})().catch(e=>{console.error(e.message);process.exitCode=1;});
