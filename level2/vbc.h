#ifndef VBC_H
#define VBC_H

#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <stdio.h>

void error(char c);
int factor(void);
int term(void);
int expr(void);

#endif