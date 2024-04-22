#include "src/server.h"
#include "src/vars.h"

int main(int argc, char **args)
{
  for(int i = 0; i < argc ; i ++)
  {
    if(!strcmp(args[i], "-d") || !strcmp(args[i], "--debug"))
      __DEBUG_MODE = 1;
  }
    server_setup();
}
