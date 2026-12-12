'use strict';
require('dotenv/config');
const fs=require('node:fs');
const {PrismaClient}=require('@prisma/client');
const c=require('./catalog.cjs');
function fail(msg){throw new Error(msg);}
function input(path){
  if(!path) fail('Specify a release catalog JSON file');
  if(fs.statSync(path).size>c.MAX_CATALOG_BYTES) fail('Catalog input exceeds size limit');
  return c.validateCatalog(JSON.parse(fs.readFileSync(path,'utf8'))).releases;
}
function key(r){return {productId_version_platform_architecture:{productId:r.id,version:r.version,platform:r.platform,architecture:r.architecture}};}
function data(r){return {productId:r.id,version:r.version,platform:r.platform,architecture:r.architecture,url:r.url,sha256:r.sha256,bytes:BigInt(r.bytes),packageName:r.packageName??null,minApi:r.minApi??null};}
function identical(row,r){return Object.entries(data(r)).every(([k,v])=>row[k]===v);}
async function execute(db,cmd,args){
  if(cmd==='seed' && args.length===0){
    await db.$transaction(c.BUILTIN.map(p=>db.product.upsert({where:{id:p.id},create:p,update:{}})));
    return 'Built-in product registry seeded (existing records preserved).';
  }
  if(!['stage','publish-preview','withdraw'].includes(cmd) || args.length!==1) fail('Usage: seed | stage <catalog.json> | publish-preview <catalog.json> | withdraw <catalog.json>');
  if(cmd==='publish-preview' && process.env.ENABLE_UNSIGNED_PREVIEW_CATALOG!=='true') fail('Explicitly enable unsigned preview catalog in .env first');
  const releases=input(args[0]);
  if(!releases.length) fail('No releases specified');
  await db.$transaction(async tx=>{
    for(const r of releases){
      const product=await tx.product.findUnique({where:{id:r.id}});
      if(!product || product.kind!=='native' || product.name!==r.name || product.division!==r.division) fail('Unknown or conflicting registered product');
      const row=await tx.release.findUnique({where:key(r)});
      if(cmd==='stage'){
        if(row && !identical(row,r)) fail('Release identity is immutable; increment version for different content');
        if(!row) await tx.release.create({data:data(r)});
        continue;
      }
      if(!row || !identical(row,r)) fail('Stage the exact release before changing its status');
      if(cmd==='publish-preview'){
        if(!product.visible || row.state==='withdrawn') fail('Hidden or withdrawn release cannot be published; create a new version');
        if(row.state==='draft') await tx.release.update({where:key(r),data:{state:'published',publishedAt:new Date()}});
      } else if(row.state!=='withdrawn') await tx.release.update({where:key(r),data:{state:'withdrawn'}});
    }
    if(cmd==='publish-preview'){
      const rows=await tx.release.findMany({where:{state:'published',product:{visible:true,kind:'native'}},include:{product:true},take:c.MAX_RELEASES+1});
      c.publicCatalog(rows,true); // Roll back if clients cannot consume the new catalog.
    }
  },{isolationLevel:'Serializable'});
  return `${cmd}: ${releases.length} release record(s) processed.`;
}
async function main(){
  c.configuration(process.env);
  const db=new PrismaClient();
  try{ console.log(await execute(db,process.argv[2],process.argv.slice(3))); }
  finally{await db.$disconnect();}
}
if(require.main===module) main().catch(err=>{
  // Avoid logging Prisma exceptions containing credentials/queries; plain operator validation is safe.
  console.error(err?.constructor===Error && !err.message.includes('DATABASE_URL') ? err.message : 'Operator command failed; check database configuration, migration state and input.');
  process.exitCode=1;
});
module.exports={execute};
