// Phase H: signed public download catalog v1; separate from legacy Hub catalog.
"use strict";
const { createPublicKey, verify, sign } = require("node:crypto");
const LIMIT=1024*1024, MAX_AGE=7*86400, MAX_BYTES=8*1024**3;
const products={
 "eleeveon.hub":{name:"Eleeveon Hub",division:"hub"},
 "eleeveon.worlds":{name:"Eleeveon Worlds",division:"applications"},
 "eleeveon.studio":{name:"Eleeveon Studio",division:"studio"},
 "eleeveon.engine":{name:"Eleeveon Engine SDK",division:"engine"}
};
function check(ok,msg){if(!ok)throw new Error(msg)}
function keys(o,expected){return o && typeof o==="object" && !Array.isArray(o) && Object.keys(o).sort().join("|")===expected.slice().sort().join("|")}
function b64(s,max){check(typeof s==="string" && s.length<=Math.ceil(max/3)*4 && /^[A-Za-z0-9+/]+={0,2}$/.test(s),"Invalid base64");const b=Buffer.from(s,"base64");check(b.length<=max && b.toString("base64")===s,"Invalid base64 encoding");return b}
function origin(value){
 const u=new URL(value);check(u.protocol==="https:" && !u.username && !u.password && !u.port && u.pathname==="/" && !u.search && !u.hash,"Dedicated HTTPS origin required");
 return u.origin;
}
function release(r,base){
 check(keys(r,["id","name","division","version","platform","architecture","format","filename","bytes","sha256"]),"Unexpected release fields");
 check(Object.hasOwn(products,r.id),"Unknown product");
 const product=products[r.id];check(r.division===product.division && r.name===product.name,"Product identity mismatch");
 check(typeof r.version==="string" && /^(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})(?:-[0-9A-Za-z]+(?:[.-][0-9A-Za-z]+)*)?$/.test(r.version) && r.version.length<=64,"Invalid version");
 let expected;
 if(r.platform==="windows" && r.architecture==="x86_64"){
   if(r.id==="eleeveon.engine"){check(r.format==="independent-sdk-zip","Wrong SDK format");expected=`${r.id}-${r.version}-windows-x86_64-ucrt64.zip`}
   else {check(r.format==="sealed-flat-zip","Wrong desktop format");expected=`${r.id}-${r.version}-windows-x86_64.zip`}
 }else if(r.id==="eleeveon.worlds" && r.platform==="android" && r.architecture==="arm64" && r.format==="apk"){
   expected=`${r.id}-${r.version}-android-arm64.apk`;
 }else throw new Error("Unsupported target");
 check(r.filename===expected,"Unexpected artifact filename");
 check(Number.isSafeInteger(r.bytes)&&r.bytes>0&&r.bytes<=(r.format==="apk"?2*1024**3:MAX_BYTES),"Invalid size");
 check(typeof r.sha256==="string" && /^[a-f0-9]{64}$/.test(r.sha256),"Invalid SHA-256");
 return {...r,url:`${base}/releases/${r.id}/${r.version}/${r.filename}`};
}
function validate(payload,base,now=Math.floor(Date.now()/1000)){
 base=origin(base);
 check(keys(payload,["schemaVersion","purpose","origin","issuedAt","expiresAt","releases"]),"Invalid catalog schema");
 check(payload.schemaVersion===1 && payload.purpose==="eleeveon-public-downloads-v1" && payload.origin===base,"Catalog origin or purpose mismatch");
 check(Number.isSafeInteger(payload.issuedAt)&&Number.isSafeInteger(payload.expiresAt)&&payload.issuedAt<=now+60&&payload.expiresAt>now&&payload.expiresAt>payload.issuedAt&&payload.expiresAt-payload.issuedAt<=MAX_AGE,"Catalog expired or invalid validity");
 check(Array.isArray(payload.releases)&&payload.releases.length<=200,"Invalid release count");
 const seen=new Set();
 return payload.releases.map(r=>{const item=release(r,base); const k=[r.id,r.version,r.platform,r.architecture].join("|");check(!seen.has(k),"Duplicate release");seen.add(k);return item});
}
function verifyCatalog(raw,key,base,now){
 check(Buffer.byteLength(raw)<=LIMIT,"Catalog too large");
 const envelope=JSON.parse(raw);
 check(keys(envelope,["algorithm","payload","signature"])&&envelope.algorithm==="Ed25519","Invalid signature envelope");
 const data=b64(envelope.payload,LIMIT),sig=b64(envelope.signature,64);
 const pub=createPublicKey({key:b64(key,128),format:"der",type:"spki"});
 check(pub.asymmetricKeyType==="ed25519"&&sig.length===64&&verify(null,data,pub,sig),"Catalog signature invalid");
 return validate(JSON.parse(data.toString("utf8")),base,now);
}
function signCatalog(payload,privateKey,base,now){
 validate(payload,base,now);
 check(privateKey.asymmetricKeyType==="ed25519","Ed25519 private key required");
 const bytes=Buffer.from(JSON.stringify(payload),"utf8");
 const envelope=JSON.stringify({algorithm:"Ed25519",payload:bytes.toString("base64"),signature:sign(null,bytes,privateKey).toString("base64")});
 check(Buffer.byteLength(envelope)<=LIMIT,"Catalog too large");return envelope;
}
async function fetchCatalog(base,key,fetcher=fetch){
 base=origin(base);const res=await fetcher(`${base}/catalog/v1/public.json`,{redirect:"error",cache:"no-store",signal:AbortSignal.timeout(7000),headers:{Accept:"application/json"}});
 check(res.ok&&res.body,"Catalog unavailable");
 const reader=res.body.getReader();let count=0;const chunks=[];
 try{for(;;){const {done,value}=await reader.read();if(done)break;count+=value.length;check(count<=LIMIT,"Catalog too large");chunks.push(Buffer.from(value));}}
 finally{await reader.cancel().catch(()=>{});reader.releaseLock()}
 return verifyCatalog(Buffer.concat(chunks).toString("utf8"),key,base);
}
module.exports={LIMIT,MAX_AGE,origin,release,validate,verifyCatalog,signCatalog,fetchCatalog};
