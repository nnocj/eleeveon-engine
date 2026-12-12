import { Controller, Get, Header, NotFoundException, Param, ServiceUnavailableException } from '@nestjs/common';
import { PrismaService } from './prisma.service';
const contract = require('../lib/catalog.cjs') as {
  publicCatalog(rows: unknown[], enabled: boolean): {schemaVersion: number; releases: unknown[]};
  MAX_RELEASES: number;
};
const publicProduct = {id:true, name:true, division:true, kind:true, description:true, url:true} as const;

@Controller('v1')
export class CatalogController {
  constructor(private readonly db: PrismaService) {}

  @Get('products')
  @Header('Cache-Control', 'no-store')
  async products() {
    try {
      const rows = await this.db.product.findMany({where:{visible:true}, select:publicProduct, orderBy:{id:'asc'}, take:501});
      if (rows.length>500) throw new Error('Product limit exceeded');
      return {schemaVersion:1, products:rows};
    } catch { throw new ServiceUnavailableException('Product catalog temporarily unavailable'); }
  }

  @Get('products/:id')
  @Header('Cache-Control', 'no-store')
  async product(@Param('id') id: string) {
    if (id.length>160 || !/^[a-z][a-z0-9-]*(?:\.[a-z][a-z0-9-]*)+$/.test(id)) throw new NotFoundException();
    let row;
    try { row = await this.db.product.findFirst({where:{id,visible:true}, select:publicProduct}); }
    catch { throw new ServiceUnavailableException('Product catalog temporarily unavailable'); }
    if (!row) throw new NotFoundException();
    return row;
  }

  // Exact schema consumed by existing Windows and Android clients. No public write routes.
  @Get('catalog')
  @Header('Cache-Control', 'no-store')
  async catalog() {
    if (process.env.ENABLE_UNSIGNED_PREVIEW_CATALOG !== 'true') return contract.publicCatalog([],false);
    try {
      const rows = await this.db.release.findMany({
        where:{state:'published',product:{visible:true,kind:'native'}},
        include:{product:true}, orderBy:[{productId:'asc'},{version:'asc'},{platform:'asc'},{architecture:'asc'}],
        take:contract.MAX_RELEASES+1
      });
      return contract.publicCatalog(rows,true);
    } catch { throw new ServiceUnavailableException('Release catalog temporarily unavailable'); }
  }
}
