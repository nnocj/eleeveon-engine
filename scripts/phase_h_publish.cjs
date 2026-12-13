#!/usr/bin/env node
// Local publisher tool. Never uploads or exposes the private key.
"use strict";
const fs=require("node:fs"), path=require("node:path"), crypto=require("node:crypto");
const {pipeline}=require("node:stream/promises");
const c=require("./phase_h_catalog.cjs");
function requireOK(ok,msg){if(!ok)throw Error(msg)}
function regular(p){const s=fs.lstatSync(p);requireOK(s.isFile()&&!s.isSymbolicLink(),"Not a regular file: "+p);return s}
async function digest(p){
 const hash=crypto.createHash("sha256");let bytes=0;
 for await(const chunk of fs.createReadStream(p)){bytes+=chunk.length;hash.update(chunk)}
 return {bytes,sha256:hash.digest("hex")};
}
async function prepare(dir,out,base,keyPath,files){
 requireOK(files.length>0&&files.length<=200,"Explicit candidate list required");
 base=c.origin(base);
 const key=crypto.createPrivateKey(fs.readFileSync(keyPath));
 requireOK(key.asymmetricKeyType==="ed25519","Ed25519 key required");
 requireOK(!fs.existsSync(out),"Choose a new output directory");
 const records=[];
 for(const filename of files){
  requireOK(/^[a-zA-Z0-9._-]{1,200}$/.test(filename)&&filename!=="."&&filename!=="..","Invalid filename");
  const source=path.join(dir,filename), side=source+".candidate.json";
  regular(source);requireOK(regular(side).size<=65536,"Oversized candidate metadata");
  const m=JSON.parse(fs.readFileSync(side,"utf8"));
  requireOK(m.filename===filename&&m.publicationStatus==="local-candidate-not-published","Not a Phase G candidate");
  if(m.format==="apk")requireOK(m.publisherSigned===true&&/^[a-f0-9]{64}$/.test(m.androidCertificateSha256),"Android release verification required");
  const names={"eleeveon.hub":"Eleeveon Hub","eleeveon.worlds":"Eleeveon Worlds","eleeveon.studio":"Eleeveon Studio","eleeveon.engine":"Eleeveon Engine SDK"};
  const r={id:m.id,name:names[m.id],division:m.division,version:m.version,platform:m.platform,architecture:m.architecture,format:m.format,filename,bytes:m.bytes,sha256:m.sha256};
  c.release(r,base);
  const actual=await digest(source);
  requireOK(actual.bytes===r.bytes&&actual.sha256===r.sha256,"Candidate hash mismatch: "+filename);
  records.push(r);
 }
 const now=Math.floor(Date.now()/1000), payload={schemaVersion:1,purpose:"eleeveon-public-downloads-v1",origin:base,issuedAt:now,expiresAt:now+c.MAX_AGE,releases:records};
 const signed=c.signCatalog(payload,key,base,now);
 const pub=crypto.createPublicKey(key).export({type:"spki",format:"der"}).toString("base64");
 c.verifyCatalog(signed,pub,base,now);
 fs.mkdirSync(out,{recursive:false});
 try{
  for(const r of records){
   const target=path.join(out,"releases",r.id,r.version,r.filename);
   fs.mkdirSync(path.dirname(target),{recursive:true});
   fs.copyFileSync(path.join(dir,r.filename),target,fs.constants.COPYFILE_EXCL);
   const actual=await digest(target);
   requireOK(actual.bytes===r.bytes&&actual.sha256===r.sha256,"Artifact changed during copy");
  }
  const cat=path.join(out,"catalog","v1","public.json");fs.mkdirSync(path.dirname(cat),{recursive:true});fs.writeFileSync(cat,signed,{flag:"wx"});
 }catch(e){fs.rmSync(out,{recursive:true,force:true});throw e}
 return {count:records.length,publicKeySpkiBase64:pub,output:out,expiresAt:new Date(payload.expiresAt*1000).toISOString()};
}
async function checkHosted(base,key,localCatalog){
 const raw=fs.readFileSync(localCatalog,"utf8"), releases=c.verifyCatalog(raw,key,base);
 for(const r of releases){
  const response=await fetch(r.url,{redirect:"error",signal:AbortSignal.timeout(30*60*1000)});
  requireOK(response.ok&&response.body,"Artifact unavailable: "+r.filename);
  const hash=crypto.createHash("sha256");let bytes=0;
  const reader=response.body.getReader();
  try{for(;;){const {done,value}=await reader.read();if(done)break;bytes+=value.length;requireOK(bytes<=r.bytes,"Remote file too large");hash.update(value)}}
  finally{await reader.cancel().catch(()=>{});reader.releaseLock()}
  requireOK(bytes===r.bytes&&hash.digest("hex")===r.sha256,"Remote hash mismatch: "+r.filename);
  console.log("Verified",r.filename);
 }
 return releases.length;
}
async function main(){
 const [cmd,...args]=process.argv.slice(2);
 if(cmd==="prepare"){
  const [dir,out,base,keyPath,approval,...files]=args;
  requireOK(dir&&out&&base&&keyPath&&approval==="--approve-tested-candidates","Usage: prepare CANDIDATES NEW_OUTPUT HTTPS_ORIGIN PRIVATE_KEY --approve-tested-candidates FILE...");
  console.log(JSON.stringify(await prepare(dir,out,base,keyPath,files),null,2));
 }else if(cmd==="check-hosted"){
  const [base,pub,local]=args;requireOK(base&&pub&&local,"Usage: check-hosted HTTPS_ORIGIN PUBLIC_KEY_BASE64 LOCAL_CATALOG");
  console.log("Verified hosted artifacts:",await checkHosted(base,pub,local));
 }else throw Error("Commands: prepare | check-hosted");
}
if(require.main===module)main().catch(e=>{console.error(e.message);process.exitCode=1});
module.exports={prepare,checkHosted};
