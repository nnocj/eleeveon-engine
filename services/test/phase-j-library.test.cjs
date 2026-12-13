'use strict';
const test=require('node:test'), assert=require('node:assert/strict');
const {snapshot,PRODUCTS}=require('../lib/account-library.cjs');
const id='00000000-0000-4000-8000-000000000001';
function db(rows=[],active=0,revoked=0){
 const calls=[];
 return {calls,entitlement:{findMany(q){calls.push(q);return Promise.resolve(rows);}},
 device:{count(q){calls.push(q);return Promise.resolve(q.where.revokedAt===null?active:revoked);}},
 $transaction(q){return Promise.all(q);}};
}
test('empty account grants nothing',async()=>{const s=await snapshot(db(),id);assert.deepEqual(s.products.map(p=>p.status),['not-granted','not-granted','not-granted']);assert.equal(s.commerce,'unavailable');});
test('reports recorded and revoked separately',async()=>{const s=await snapshot(db([{productId:PRODUCTS[0],revokedAt:null},{productId:PRODUCTS[1],revokedAt:new Date()}],2,1),id);assert.deepEqual(s.products.map(p=>p.status),['granted','revoked','not-granted']);assert.equal(s.activeDevices,2);assert.equal(s.revokedDevices,1);});
test('all queries scoped to account ID',async()=>{const d=db();await snapshot(d,id);assert.equal(d.calls.length,3);assert.ok(d.calls.every(q=>q.where.accountId===id));});
test('invalid account never queries DB',async()=>{const d=db();await assert.rejects(()=>snapshot(d,'someone'),/Invalid/);assert.equal(d.calls.length,0);});
test('rejects unexpected products',async()=>{await assert.rejects(()=>snapshot(db([{productId:'other',revokedAt:null}]),id),/Unexpected/);});
test('rejects duplicate products',async()=>{const row={productId:PRODUCTS[0],revokedAt:null};await assert.rejects(()=>snapshot(db([row,row]),id),/Unexpected/);});
test('rejects invalid count',async()=>{await assert.rejects(()=>snapshot(db([], -1),id),/Invalid count/);});
