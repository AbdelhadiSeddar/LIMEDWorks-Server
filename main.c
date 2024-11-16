#include "src/server.h"
#include "src/vars.h"

int main(int argc, char **args)
{
  // Check for SNF Version
  if(strcmp("0.0.2-alpha", _SNF_VER) > 0)
  {
    fprintf(stderr, "SNF Version too low! Expected >= 0.0.2-alpha but found %s\n", _SNF_VER);
    exit(EXIT_FAILURE);
  }
  fprintf(stderr, "SNF Version %s loaded\n", _SNF_VER);

  for(int i = 0; i < argc ; i ++)
  {
    if(!strcmp(args[i], "-d") || !strcmp(args[i], "--debug"))
      __DEBUG_MODE = 1;
  }
    server_setup();
}
