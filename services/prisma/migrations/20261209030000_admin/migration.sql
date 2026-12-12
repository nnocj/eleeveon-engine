CREATE TABLE "AdminAudit" (
  "id" UUID NOT NULL PRIMARY KEY,
  "actorIssuer" VARCHAR(512) NOT NULL,
  "actorSubject" VARCHAR(255) NOT NULL,
  "action" VARCHAR(40) NOT NULL,
  "target" VARCHAR(512) NOT NULL,
  "createdAt" TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP
);
CREATE INDEX "AdminAudit_createdAt_id_idx" ON "AdminAudit"("createdAt", "id");
