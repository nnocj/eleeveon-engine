'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const a=require('../lib/accounts.cjs');
const cfg=a.configuration({ENABLE_ACCOUNTS:'true',OIDC_ISSUER:'https://accounts.example/realms/eleeveon',OIDC_RESOURCE_CLIENT_ID:'eleeveon-services',OIDC_RESOURCE_CLIENT_SECRET:'test-secret-123456789'});
const expiry=Math.floor(Date.now()/1000)+120;
const valid={active:true,iss:cfg.issuer,typ:'Bearer',aud:['eleeveon-services'],azp:'eleeveon-website',exp:expiry,sub:'subject'};
const mock=(d)=>async()=>new Response(JSON.stringify(d));
test('web client only accepted on explicitly scoped endpoint',async()=>{
 await assert.rejects(()=>a.authenticate('Bearer t',cfg,mock(valid)),a.InvalidToken);
 assert.deepEqual(await a.authenticateSession('Bearer t',cfg,mock(valid),['eleeveon-website']),{identity:{issuer:cfg.issuer,subject:'subject'},expiresAt:expiry});
 await assert.rejects(()=>a.authenticateSession('Bearer t',cfg,mock({...valid,azp:'eleeveon-hub-desktop'}),['eleeveon-website']),a.InvalidToken);
});
test('web identity ignores email and rejects wrong audience or expired access',async()=>{
 for(const patch of [{aud:['eleeveon-website']},{exp:0},{active:false},{typ:'ID'}]) await assert.rejects(()=>a.authenticateSession('Bearer t',cfg,mock({...valid,...patch}),['eleeveon-website']),a.InvalidToken);
 const r=await a.authenticateSession('Bearer t',cfg,mock({...valid,email:'unverified@example.org'}),['eleeveon-website']);
 assert.equal(r.identity.subject,'subject');assert.equal(r.identity.email,undefined);
});
