#ifndef HAIKU_H
#define HAIKU_H

#include <stdbool.h>

bool haiku_validate_line(const char *line);
const char *haiku_error_poem(void);

#endif
