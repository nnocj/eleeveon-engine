import 'reflect-metadata';
import 'dotenv/config';
import { Module } from '@nestjs/common';
import { NestFactory } from '@nestjs/core';
import { PrismaService } from './prisma.service';
import { CatalogController } from './catalog.controller';
import { LicenceController } from './licence.controller';
import { AccountController } from './account.controller';
import { AdminController, AdminPageController } from './admin.controller';
import { HealthController } from './health.controller';
const contract = require('../lib/catalog.cjs') as {configuration(env:NodeJS.ProcessEnv):{host:string;port:number;preview:boolean}};

@Module({providers:[PrismaService],controllers:[CatalogController,HealthController,AccountController,LicenceController,AdminController,AdminPageController]})
class AppModule {}

async function bootstrap() {
  const config=contract.configuration(process.env);
  const accounts=require('../lib/accounts.cjs').configuration(process.env);
  require('../lib/licences.cjs').configuration(process.env, accounts);
  require('../lib/admin.cjs').configuration(process.env, accounts);
  const app=await NestFactory.create(AppModule,{logger:['log','warn','error'],abortOnError:false});
  app.getHttpAdapter().getInstance().disable('x-powered-by');
  app.use(['/admin','/v1/admin'], (_req:unknown,res:{setHeader(name:string,value:string):void},next:()=>void)=>{
    res.setHeader('Cache-Control','no-store');
    res.setHeader('X-Content-Type-Options','nosniff');
    res.setHeader('Referrer-Policy','no-referrer');
    res.setHeader('X-Frame-Options','DENY');
    next();
  });
  app.enableShutdownHooks();
  await app.listen(config.port,config.host);
  if(config.preview) console.warn('Unsigned developer-preview catalog is enabled; do not publish as a production trust source.');
}
bootstrap().catch(()=>{console.error('Services startup failed. Verify .env, database connectivity and migrations.');process.exitCode=1;});
