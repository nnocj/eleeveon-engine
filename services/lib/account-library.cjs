'use strict';
// Read-only account library. Never creates entitlements, activates devices or accepts an account ID from a request.
const PRODUCTS=Object.freeze(['eleeveon.worlds','eleeveon.studio','eleeveon.engine']);
const MAX=2147483647;
function count(n){if(!Number.isSafeInteger(n)||n<0||n>MAX)throw Error('Invalid count');return n;}
async function snapshot(db,accountId) {
  if(typeof accountId!=='string'||!/^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i.test(accountId)) throw Error('Invalid authenticated account');
  const [rows,activeDevices,revokedDevices]=await db.$transaction([
    db.entitlement.findMany({where:{accountId,productId:{in:[...PRODUCTS]}},select:{productId:true,revokedAt:true}}),
    db.device.count({where:{accountId,revokedAt:null}}),
    db.device.count({where:{accountId,revokedAt:{not:null}}})
  ]);
  const byProduct=new Map();
  for(const r of rows){
    if(!PRODUCTS.includes(r.productId)||byProduct.has(r.productId))throw Error('Unexpected entitlement');
    byProduct.set(r.productId,r.revokedAt===null?'granted':'revoked');
  }
  return {schemaVersion:1,products:PRODUCTS.map(productId=>({productId,status:byProduct.get(productId)||'not-granted'})),
    activeDevices:count(activeDevices),revokedDevices:count(revokedDevices),commerce:'unavailable'};
}
module.exports={snapshot,PRODUCTS};
