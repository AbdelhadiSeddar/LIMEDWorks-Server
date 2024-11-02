#include "OPTION.h"
#include "../vars.h"
#include <string.h>

int is_OPTIONS(const char *M) 
{
  return !strcmp(M, "OPTIONS");
}

void OPTIONS_handle_preflight(int sock)
{
  if (sock < 0)
    return;

  char *RESPONSE = calloc(__MAX_HEADER_SIZE, sizeof(char));
  snprintf(RESPONSE, __MAX_HEADER_SIZE,
          "HTTP/1.1 200 OK\r\n"
          /// TODO: Add a date for OPTIONS preflight handling.
          "Server: LIMEDWorks-APIServer/0.0.1\r\n"
          "Access-Control-Allow-Origin: https://%s \r\n"
          "Access-Control-Allow-Methods: %s\r\n"
          "Access-Control-Allow-Headers: Content-Type\r\n"
          "Access-Control-Max-Age: 0\r\n\r\n",
          __FRONT_URL,
          __HANDLED_METHODS);
  send(
    sock,
    RESPONSE,
    __MAX_HEADER_SIZE,
    0);
  free(RESPONSE);
}
