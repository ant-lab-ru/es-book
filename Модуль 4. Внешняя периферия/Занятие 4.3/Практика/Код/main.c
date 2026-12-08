#include "api/api.h"
#include "api-callbacks.h"
#include "platform/platform.h"
#include "middleware/middleware.h"

int main(void)
{
    pif_t *pif = platform_init();
    middleware_t *middleware = middleware_init(pif);

    api_init(middleware);
    stdio_text_protocol_init();

    while (1)
    {
        const command_t *command = stdio_text_protocol_handle_with_tail();
        if (command != NULL)
        {
            api_handle(command);
        }
    }
}
