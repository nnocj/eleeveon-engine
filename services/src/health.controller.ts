import { Controller, Get, Header, ServiceUnavailableException } from '@nestjs/common';
import { PrismaService } from './prisma.service';
@Controller('health')
export class HealthController {
  constructor(private readonly db: PrismaService) {}
  @Get()
  @Header('Cache-Control','no-store')
  live() { return {status:'ok', service:'eleeveon-services'}; }
  @Get('ready')
  @Header('Cache-Control','no-store')
  async ready() {
    try { await this.db.$queryRaw`SELECT 1`; return {status:'ready'}; }
    catch { throw new ServiceUnavailableException('Database unavailable'); }
  }
}
