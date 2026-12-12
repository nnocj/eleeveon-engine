import { BadRequestException, Body, ConflictException, Controller, ForbiddenException, Get, Header, Headers, NotFoundException, Param, Post, Query, ServiceUnavailableException, UnauthorizedException } from '@nestjs/common';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { PrismaService } from './prisma.service';
const auth=require('../lib/accounts.cjs');
const admin=require('../lib/admin.cjs');
const asset=(name:string)=>readFileSync(join(__dirname,'../admin',name),'utf8');
function config(){return admin.configuration(process.env,auth.configuration(process.env));}
function fail(e:unknown):never {
  if(e instanceof auth.InvalidToken)throw new UnauthorizedException('Invalid administrator session');
  if(e instanceof admin.Forbidden)throw new ForbiddenException('Administrator required');
  if(e instanceof admin.Invalid)throw new BadRequestException('Invalid administrative request');
  if(e instanceof admin.Conflict)throw new ConflictException((e as Error).message);
  if(e instanceof admin.Missing)throw new NotFoundException('Record not found');
  throw new ServiceUnavailableException('Administration unavailable; retry or check service configuration');
}
@Controller('admin')
export class AdminPageController {
  @Get('/') @Header('Content-Type','text/html; charset=utf-8')
  @Header('Content-Security-Policy',"default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self' https:; base-uri 'none'; frame-ancestors 'none'; form-action 'none'")
  page(){if(!config())throw new NotFoundException();return asset('index.html');}
  @Get('app.js') @Header('Content-Type','application/javascript; charset=utf-8')
  js(){if(!config())throw new NotFoundException();return asset('app.js');}
  @Get('style.css') @Header('Content-Type','text/css; charset=utf-8')
  css(){if(!config())throw new NotFoundException();return asset('style.css');}
  @Get('config') settings(){const c=config();if(!c)throw new NotFoundException();return {issuer:c.accounts.issuer,client:c.client,redirectUri:c.url,preview:process.env.ENABLE_UNSIGNED_PREVIEW_CATALOG==='true'};}
}
@Controller('v1/admin')
export class AdminController {
  constructor(private readonly db:PrismaService){}
  @Get('overview') async overview(@Headers('authorization') header:string|undefined){try{await admin.authorize(header,config());return await admin.overview(this.db);}catch(e){fail(e);}}
  @Get('records/:table') async records(@Headers('authorization') header:string|undefined,@Param('table') table:string,@Query('page') page:string|undefined){try{await admin.authorize(header,config());return await admin.list(this.db,table,page);}catch(e){fail(e);}}
  @Post('actions') async action(@Headers('authorization') header:string|undefined,@Body() body:unknown){try{const actor=await admin.authorize(header,config());return await admin.mutate(this.db,actor,body,process.env.ENABLE_UNSIGNED_PREVIEW_CATALOG==='true');}catch(e){fail(e);}}
}
