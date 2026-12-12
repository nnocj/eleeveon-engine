'use strict';
const auth=require('./accounts.cjs');
const catalog=require('./catalog.cjs');
const {uuid}=require('./licences.cjs');
const CLIENT='eleeveon-admin';
class Forbidden extends Error {}
class Invalid extends Error {}
class Conflict extends Error {}
class Missing extends Error {}
function need(ok){if(!ok)throw new Invalid('Invalid administrative request');}
function shape(body,keys){need(body&&typeof body==='object'&&!Array.isArray(body)&&Object.keys(body).sort().join(',')===keys.sort().join(','));}
function id(s){need(typeof s==='string'&&s.length<=160&&/^[a-z][a-z0-9-]*(?:\.[a-z][a-z0-9-]*)+$/.test(s));return s;}
function uid(s){try{return uuid(s);}catch{throw new Invalid('Invalid UUID');}}
function configuration(env,accounts){
  if(![undefined,'false','true'].includes(env.ENABLE_ADMIN))throw Error('Invalid admin flag');
  if(env.ENABLE_ADMIN!=='true')return null;
  if(!accounts)throw Error('Admin requires accounts');
  const subjects=JSON.parse(env.ADMIN_SUBJECTS_JSON||'[]');
  if(!Array.isArray(subjects)||subjects.length<1||subjects.length>50||subjects.some(s=>typeof s!=='string'||!s.trim()||s.length>255||/[\x00-\x1f\x7f]/.test(s)))throw Error('Configure admin subjects');
  const url=new URL(env.ADMIN_DASHBOARD_URL||'');
  if(url.protocol!=='https:'||url.username||url.password||url.search||url.hash||url.pathname!=='/admin/')throw Error('Configure exact HTTPS /admin/ URL');
  return {accounts,subjects:new Set(subjects),url:url.href,client:CLIENT};
}
async function authorize(header,config,fetcher=fetch){
  if(!config)throw new Forbidden('Administration disabled');
  const actor=await auth.authenticate(header,config.accounts,fetcher,[CLIENT]);
  if(!config.subjects.has(actor.subject))throw new Forbidden('Administrator required');
  return actor;
}
const PAGE_SIZE=50;
const tables={products:'product',releases:'release',accounts:'account',entitlements:'entitlement',devices:'device',activations:'activation',audit:'adminAudit'};
function page(value){need(value===undefined||typeof value==='string'&&/^(0|[1-9][0-9]{0,3})$/.test(value));return Number(value||0);}
async function overview(db){const entries=await Promise.all(Object.entries(tables).map(async ([k,v])=>[k,await db[v].count()]));return Object.fromEntries(entries);}
async function list(db,table,offset){
  need(Object.hasOwn(tables,table));const n=page(offset);
  const order={products:[{id:'asc'}],releases:[{createdAt:'desc'},{id:'desc'}],accounts:[{createdAt:'desc'},{id:'desc'}],entitlements:[{accountId:'asc'},{productId:'asc'}],devices:[{accountId:'asc'},{installationId:'asc'}],activations:[{accountId:'asc'},{installationId:'asc'},{productId:'asc'}],audit:[{createdAt:'desc'},{id:'desc'}]};
  const select={accounts:{id:true,createdAt:true,updatedAt:true},audit:{id:true,actorSubject:true,action:true,target:true,createdAt:true}};
  const rows=await db[tables[table]].findMany({skip:n*PAGE_SIZE,take:PAGE_SIZE+1,orderBy:order[table],...(select[table]?{select:select[table]}:{})});
  return {page:n,hasMore:rows.length>PAGE_SIZE,rows:rows.slice(0,PAGE_SIZE).map(r=>Object.fromEntries(Object.entries(r).map(([k,v])=>[k,typeof v==='bigint'?v.toString():v])))};
}
function command(body){
  need(body&&typeof body==='object');
  switch(body.action){
    case 'stage': {shape(body,['action','release']);let r;try{r=catalog.validateCatalog({schemaVersion:1,releases:[body.release]}).releases[0];}catch{throw new Invalid('Invalid release metadata');}return {action:body.action,release:r};}
    case 'publish-preview':case 'withdraw':shape(body,['action','releaseId']);return {action:body.action,releaseId:uid(body.releaseId)};
    case 'set-visibility':shape(body,['action','productId','visible']);need(typeof body.visible==='boolean');return {action:body.action,productId:id(body.productId),visible:body.visible};
    case 'revoke-entitlement':shape(body,['action','accountId','productId']);return {action:body.action,accountId:uid(body.accountId),productId:id(body.productId)};
    case 'revoke-device':shape(body,['action','accountId','installationId']);return {action:body.action,accountId:uid(body.accountId),installationId:uid(body.installationId)};
    default:throw new Invalid('Unknown action');
  }
}
async function mutate(db,actor,body,preview){
  const c=command(body);
  return db.$transaction(async tx=>{
    let target;
    if(c.action==='stage'){
      const r=c.release,product=await tx.product.findUnique({where:{id:r.id}});
      if(!product||product.kind!=='native'||product.name!==r.name||product.division!==r.division)throw new Conflict('Unknown or conflicting product');
      const identity={productId:r.id,version:r.version,platform:r.platform,architecture:r.architecture};
      const data={...identity,url:r.url,sha256:r.sha256,bytes:BigInt(r.bytes),packageName:r.packageName??null,minApi:r.minApi??null};
      const row=await tx.release.findUnique({where:{productId_version_platform_architecture:identity}});
      if(row&&Object.entries(data).some(([k,v])=>row[k]!==v))throw new Conflict('Release content immutable; increment version');
      target=(row||await tx.release.create({data})).id;
    }else if(c.action==='publish-preview'||c.action==='withdraw'){
      target=c.releaseId;
      const row=await tx.release.findUnique({where:{id:target},include:{product:true}});
      if(!row)throw new Missing('Release not found');
      if(c.action==='publish-preview'){
        if(!preview||!row.product.visible||row.product.kind!=='native'||row.state==='withdrawn')throw new Conflict('Preview publication disabled or release unavailable');
        if(row.state==='draft')await tx.release.update({where:{id:target},data:{state:'published',publishedAt:new Date()}});
      }else if(row.state!=='withdrawn')await tx.release.update({where:{id:target},data:{state:'withdrawn'}});
    }else if(c.action==='set-visibility'){
      target=c.productId;
      const r=await tx.product.updateMany({where:{id:target},data:{visible:c.visible}});if(r.count!==1)throw new Missing('Product not found');
    }else{
      const entitlement=c.action==='revoke-entitlement';
      const where={accountId:c.accountId,...(entitlement?{productId:c.productId}:{installationId:c.installationId})};
      target=Object.values(where).join('/');const model=entitlement?tx.entitlement:tx.device;
      const row=await model.findFirst({where});if(!row)throw new Missing('Record not found');
      if(!row.revokedAt)await model.updateMany({where:{...where,revokedAt:null},data:{revokedAt:new Date()}});
    }
    // Validate client contract before changing the visible catalog, including unhiding a product.
    if(c.action==='publish-preview'||(c.action==='set-visibility'&&c.visible)){
      const rows=await tx.release.findMany({where:{state:'published',product:{visible:true,kind:'native'}},include:{product:true},take:catalog.MAX_RELEASES+1});
      try{catalog.publicCatalog(rows,true);}catch{throw new Conflict('Published catalog would be invalid');}
    }
    await tx.adminAudit.create({data:{actorIssuer:actor.issuer,actorSubject:actor.subject,action:c.action,target}});
    return {schemaVersion:1,action:c.action,target};
  },{isolationLevel:'Serializable'});
}
module.exports={CLIENT,configuration,authorize,overview,list,command,mutate,Forbidden,Invalid,Conflict,Missing};
