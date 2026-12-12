import { BadRequestException, Body, Controller, ForbiddenException, Header, Headers, Post, ServiceUnavailableException, UnauthorizedException } from '@nestjs/common';
import { PrismaService } from './prisma.service';
const auth=require('../lib/accounts.cjs');
const licensing=require('../lib/licences.cjs');
@Controller('v1/licences')
export class LicenceController {
  constructor(private readonly db:PrismaService) {}
  private async context(header:string|undefined) {
    const ac=auth.configuration(process.env), lc=licensing.configuration(process.env,ac);
    if(!lc)throw new ServiceUnavailableException('Licensing not configured');
    let identity:{issuer:string;subject:string};
    try {identity=await auth.authenticate(header,ac);} catch(e){if(e instanceof auth.InvalidToken)throw new UnauthorizedException('Invalid session');throw new ServiceUnavailableException('Account provider unavailable');}
    const account=await this.db.account.upsert({where:{issuer_subject:identity},create:identity,update:{},select:{id:true}});
    return {accountId:account.id,key:lc.key};
  }
  @Post('activate')
  @Header('Cache-Control','no-store')
  async activate(@Headers('authorization') header:string|undefined,@Body() body:unknown){
    let a:{installationId:string;platform:string;productId:string};try{a=licensing.activation(body);}catch{throw new BadRequestException('Invalid activation request');}
    const {accountId,key}=await this.context(header);
    try {await this.db.$transaction(async tx=>licensing.grant(tx,accountId,a),{isolationLevel:'Serializable'});}
    catch(e){if(e instanceof licensing.Denied)throw new ForbiddenException('Product or installation unavailable');throw new ServiceUnavailableException('Activation could not be committed; retry');}
    return licensing.issue(key,accountId,a);
  }
  @Post('list')
  @Header('Cache-Control','no-store')
  async list(@Headers('authorization') header:string|undefined){const {accountId}=await this.context(header);const [entitlements,devices]=await Promise.all([this.db.entitlement.findMany({where:{accountId},select:{productId:true,grantedAt:true,revokedAt:true},orderBy:{productId:'asc'}}),this.db.device.findMany({where:{accountId},select:{installationId:true,platform:true,createdAt:true,lastIssuedAt:true,revokedAt:true,activations:{select:{productId:true,firstIssuedAt:true,lastIssuedAt:true},orderBy:{productId:'asc'}}},orderBy:{createdAt:'desc'}})]);return {schemaVersion:1,entitlements,devices};}
  @Post('revoke-device')
  @Header('Cache-Control','no-store')
  async revoke(@Headers('authorization') header:string|undefined,@Body() body:unknown){let id:string;try{if(!body||typeof body!=='object'||Object.keys(body).length!==1)throw Error();id=licensing.uuid((body as {installationId:unknown}).installationId);}catch{throw new BadRequestException('Invalid installation ID');}const {accountId}=await this.context(header);await this.db.device.updateMany({where:{accountId,installationId:id,revokedAt:null},data:{revokedAt:new Date()}});return {schemaVersion:1};}
}
