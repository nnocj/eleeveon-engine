const {test}=require("node:test"),assert=require("node:assert/strict");
const fs=require("node:fs"),os=require("node:os"),path=require("node:path"),crypto=require("node:crypto");
const c=require("../scripts/phase_h_catalog.cjs"),{prepare}=require("../scripts/phase_h_publish.cjs");
const base="https://downloads.eleeveon.com",now=2000000000;
const pair=crypto.generateKeyPairSync("ed25519"),pub=pair.publicKey.export({type:"spki",format:"der"}).toString("base64");
const r={id:"eleeveon.worlds",name:"Eleeveon Worlds",division:"applications",version:"0.1.0",platform:"windows",architecture:"x86_64",format:"sealed-flat-zip",filename:"eleeveon.worlds-0.1.0-windows-x86_64.zip",bytes:7,sha256:crypto.createHash("sha256").update("fixture").digest("hex")};
const payload=(releases=[r])=>({schemaVersion:1,purpose:"eleeveon-public-downloads-v1",origin:base,issuedAt:now,expiresAt:now+3600,releases});
const signed=()=>c.signCatalog(payload(),pair.privateKey,base,now);
test("signed valid catalog and derived URL",()=>assert.equal(c.verifyCatalog(signed(),pub,base,now)[0].url,`${base}/releases/${r.id}/${r.version}/${r.filename}`));
test("wrong publisher",()=>assert.throws(()=>c.verifyCatalog(signed(),crypto.generateKeyPairSync("ed25519").publicKey.export({type:"spki",format:"der"}).toString("base64"),base,now)));
test("tampered payload",()=>{const x=JSON.parse(signed());x.payload=Buffer.from(JSON.stringify(payload([{...r,bytes:8}]))).toString("base64");assert.throws(()=>c.verifyCatalog(JSON.stringify(x),pub,base,now),/signature/)});
test("expired",()=>assert.throws(()=>c.verifyCatalog(signed(),pub,base,now+3600),/expired/));
test("future and excessive validity",()=>{assert.throws(()=>c.validate(payload(),base,now-100));assert.throws(()=>c.validate({...payload(),expiresAt:now+c.MAX_AGE+1},base,now))});
test("wrong origin",()=>assert.throws(()=>c.verifyCatalog(signed(),pub,"https://other.example",now),/origin/));
test("duplicate target",()=>assert.throws(()=>c.validate(payload([r,r]),base,now),/Duplicate/));
test("unsafe URLs and filenames",()=>{for(const b of ["http://example.com","https://a:b@example.com","https://example.com:1234","https://example.com/path"])assert.throws(()=>c.origin(b));for(const f of ["../x.zip","bad.zip","https://bad.example/a.zip"])assert.throws(()=>c.release({...r,filename:f},base))});
test("injected URL and incompatible target",()=>{assert.throws(()=>c.release({...r,url:"https://evil.example"},base));assert.throws(()=>c.release({...r,platform:"linux"},base));assert.throws(()=>c.release({...r,id:"unknown"},base))});
test("oversized envelopes",()=>assert.throws(()=>c.verifyCatalog("x".repeat(c.LIMIT+1),pub,base,now),/large/));
test("empty catalog for withdrawing releases",()=>assert.deepEqual(c.verifyCatalog(c.signCatalog(payload([]),pair.privateKey,base,now),pub,base,now),[]));
test("fetch rejects oversized stream",async()=>{await assert.rejects(c.fetchCatalog(base,pub,async(u,o)=>{assert.equal(o.redirect,"error");return new Response(new Uint8Array(c.LIMIT+1))}),/large/)});
test("fetch rejects redirect failure",async()=>{await assert.rejects(c.fetchCatalog(base,pub,async()=>{throw new Error("redirect")}),/redirect/)});
test("publisher output, overwrite refusal, tamper rejection",async()=>{
 const temp=fs.mkdtempSync(path.join(os.tmpdir(),"phase-h-"));
 try{
 const dir=path.join(temp,"candidates"),out=path.join(temp,"out"),key=path.join(temp,"key.pem");
 fs.mkdirSync(dir);fs.writeFileSync(key,pair.privateKey.export({type:"pkcs8",format:"pem"}));
 const file=path.join(dir,r.filename);fs.writeFileSync(file,"fixture");
 fs.writeFileSync(file+".candidate.json",JSON.stringify({...r,publicationStatus:"local-candidate-not-published"}));
 const result=await prepare(dir,out,base,key,[r.filename]);
 assert.equal(result.count,1);assert.equal(result.publicKeySpkiBase64,pub);
 const catalog=fs.readFileSync(path.join(out,"catalog/v1/public.json"),"utf8");
 assert.equal(c.verifyCatalog(catalog,pub,base)[0].sha256,r.sha256);
 assert.equal(fs.readFileSync(path.join(out,"releases",r.id,r.version,r.filename),"utf8"),"fixture");
 await assert.rejects(prepare(dir,out,base,key,[r.filename]),/new output/);
 fs.writeFileSync(file,"altered");
 await assert.rejects(prepare(dir,path.join(temp,"bad"),base,key,[r.filename]),/hash mismatch/);
 assert.equal(fs.existsSync(path.join(temp,"bad")),false);
 }finally{fs.rmSync(temp,{recursive:true,force:true})}
});
