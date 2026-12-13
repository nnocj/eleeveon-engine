const test=require('node:test'),assert=require('node:assert/strict');
const a=require('../lib/accounts.cjs');
const cfg=a.configuration({ENABLE_ACCOUNTS:'true',OIDC_ISSUER:'https://accounts.example/realms/eleeveon',OIDC_RESOURCE_CLIENT_ID:'eleeveon-services',OIDC_RESOURCE_CLIENT_SECRET:'test-secret-not-real-123'});
const valid={active:true,iss:cfg.issuer,typ:'Bearer',aud:['eleeveon-services'],azp:'eleeveon-hub-desktop',exp:Math.floor(Date.now()/1000)+120,sub:'stable-subject'};
const mock=d=>async()=>new Response(JSON.stringify(d));
test('name and email are display-only',async()=>{
 const r=await a.authenticateSession('Bearer t',cfg,mock({...valid,name:'Test User',email:'test@example.test',email_verified:true,picture:'https://outside.test/photo',access_token:'secret'}));
 assert.deepEqual(r.identity,{issuer:cfg.issuer,subject:'stable-subject'});
 assert.deepEqual(r.profile,{name:'Test User',email:'test@example.test',emailVerified:true});
});
test('unverified email is not treated as verified',async()=>{
 const r=await a.authenticateSession('Bearer t',cfg,mock({...valid,email:'test@example.test',email_verified:'true'}));
 assert.equal(r.profile.emailVerified,false);
});
test('oversize and control characters excluded',async()=>{
 const r=await a.authenticateSession('Bearer t',cfg,mock({...valid,name:'bad\nname',email:'a'.repeat(255)}));
 assert.equal(r.profile,undefined);
});
test('wrong audience rejects even plausible profile',async()=>{
 await assert.rejects(()=>a.authenticateSession('Bearer t',cfg,mock({...valid,aud:['other'],name:'Test User'})),a.InvalidToken);
});
