#define _GNU_SOURCE
#include "gl_profile.h"
#include <sys/system_properties.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Stand-in for bionic's property getter so the same sources build against a
 * plain arm-linux-gnueabihf cross toolchain.  On the device `getprop` is
 * available to the shell user, which is all the profile matcher needs. */
int __system_property_get(const char *name, char *value) {
    if (!name || !value)
        return 0;
    char command[256];
    int n = snprintf(command, sizeof(command), "getprop '%s'", name);
    if (n <= 0 || (size_t)n >= sizeof(command))
        return 0;
    FILE *pipe = popen(command, "r");
    if (!pipe)
        return 0;
    value[0] = 0;
    if (fgets(value, PROP_VALUE_MAX, pipe)) {
        size_t length = strlen(value);
        while (length && (value[length - 1] == '\n' || value[length - 1] == '\r'))
            value[--length] = 0;
    }
    pclose(pipe);
    return (int)strlen(value);
}
