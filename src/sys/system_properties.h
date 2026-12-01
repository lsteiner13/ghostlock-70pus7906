#ifndef GL_SYSTEM_PROPERTIES_SHIM_H
#define GL_SYSTEM_PROPERTIES_SHIM_H

#define PROP_VALUE_MAX 92

#ifdef __cplusplus
extern "C" {
#endif

int __system_property_get(const char *name, char *value);

#ifdef __cplusplus
}
#endif

#endif
