#include <string.h>
#include <stdlib.h>
typedef struct alpha_token_t {
  unsigned int     numline;
  unsigned int     numToken;
  char          *content;
  char          *type;
  char *specific;
  struct alpha_token_t *next;

}alpha_token_t;


