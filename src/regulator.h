#ifndef REGULATOR_H
#define REGULATOR_H

#include <stdbool.h>

void regulator_start(void);
void set_enabled_regulator(bool enable);
void toggle_enabled_regulator(void);

#endif /* REGULATOR_H */

