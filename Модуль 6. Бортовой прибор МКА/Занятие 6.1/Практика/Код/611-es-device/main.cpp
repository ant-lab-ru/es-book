#include "es-platform.h"
#include "es-logic.h"
#include "es-mw/es-middleware.h"

#include "ant-lib/elog.h"

ELOG_NAME("MAIN");

static const uint16_t ES_ANET_ADDR = 30;
static const char*    ES_NAME      = "es1";

EsPlatform   platform;
EsMiddleware middleware;
EsLogic      logic;

int main()
{
    es_pif_t pif = platform.init();
    es_mif_t mif = middleware.init(pif, ES_ANET_ADDR, ES_NAME);

    int rc = logic.init(mif, ES_NAME, ES_ANET_ADDR);
    ELOG_INFO("logic init rc %d", rc);

    while (1)
    {
        middleware.handle();
        logic.handle();
    }
}
