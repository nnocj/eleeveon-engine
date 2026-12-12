import { Controller, Headers, Header, Post, ServiceUnavailableException, UnauthorizedException } from '@nestjs/common';
import { PrismaService } from './prisma.service';
const auth = require('../lib/accounts.cjs') as {
  configuration(env:NodeJS.ProcessEnv): unknown;
  authenticate(header:string|undefined,config:unknown):Promise<{issuer:string;subject:string}>;
  InvalidToken: new (...args:any[])=>Error;
};
@Controller('v1')
export class AccountController {
  constructor(private readonly db:PrismaService) {}
  @Post('account/session')
  @Header('Cache-Control','no-store')
  async session(@Headers('authorization') header:string|undefined) {
    const config=auth.configuration(process.env);
    if(!config) throw new ServiceUnavailableException('Accounts are not configured');
    let identity;
    try {identity=await auth.authenticate(header,config);}
    catch(error) {if(error instanceof auth.InvalidToken)throw new UnauthorizedException('Invalid or expired session');throw new ServiceUnavailableException('Account provider unavailable');}
    try {
      const account=await this.db.account.upsert({where:{issuer_subject:identity},create:identity,update:{},select:{id:true}});
      return {schemaVersion:1,accountId:account.id};
    } catch {throw new ServiceUnavailableException('Account database unavailable');}
  }
}
