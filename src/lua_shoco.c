#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "shoco.h"

#include "lua.h"
#include "lauxlib.h"

#ifndef LUA_VERSION_NUM
#error "Lua headers must define LUA_VERSION_NUM"
#endif

#ifndef LUAMOD_API
#define LUAMOD_API LUA_API
#endif

#if LUA_VERSION_NUM < 502
#define luaL_newlib(L, l) (lua_newtable((L)), luaL_register((L), NULL, (l)))
#define luaL_setfuncs(L, l, n) (void)(n), luaL_register((L), NULL, (l))
#endif

/* doubling growth helper that checks for overflow */
static int grow_buffer(char **buf, size_t *size) {
  if (*size > (SIZE_MAX / 2)) {
    return 0;
  }
  size_t new_size = (*size) ? (*size) * 2 : 1;
  char *new_buf = (char *)realloc(*buf, new_size);
  if (!new_buf) {
    return 0;
  }
  *buf = new_buf;
  *size = new_size;
  return 1;
}

static int l_shoco_compress(lua_State *L) {
  size_t in_len = 0;
  const char *in = luaL_checklstring(L, 1, &in_len);

  size_t bufsize = (in_len * 2) + 1;
  if (bufsize == 0) {
    bufsize = 1;
  }

  char *buffer = (char *)malloc(bufsize);
  if (!buffer) {
    return luaL_error(L, "shoco.compress: out of memory");
  }

  for (;;) {
    size_t out_len = shoco_compress(in, in_len, buffer, bufsize);
    if (out_len == bufsize + 1) {
      if (!grow_buffer(&buffer, &bufsize)) {
        free(buffer);
        return luaL_error(L, "shoco.compress: output exceeds available memory");
      }
      continue;
    }

    lua_pushlstring(L, buffer, out_len);
    free(buffer);
    return 1;
  }
}

static int l_shoco_decompress(lua_State *L) {
  size_t in_len = 0;
  const char *in = luaL_checklstring(L, 1, &in_len);

  size_t bufsize = 0;
  if (!lua_isnoneornil(L, 2)) {
    lua_Integer hint = luaL_checkinteger(L, 2);
    if (hint <= 0) {
      return luaL_error(L, "shoco.decompress: expected positive size hint");
    }
    bufsize = (size_t)hint;
  } else {
    bufsize = (in_len * 4) + 16;
  }

  if (bufsize == 0) {
    bufsize = 16;
  }

  char *buffer = (char *)malloc(bufsize);
  if (!buffer) {
    return luaL_error(L, "shoco.decompress: out of memory");
  }

  for (;;) {
    size_t out_len = shoco_decompress(in, in_len, buffer, bufsize);
    if (out_len == SIZE_MAX) {
      free(buffer);
      return luaL_error(L, "shoco.decompress: invalid compressed payload");
    }
    if (out_len == bufsize + 1) {
      if (!grow_buffer(&buffer, &bufsize)) {
        free(buffer);
        return luaL_error(L, "shoco.decompress: output exceeds available memory");
      }
      continue;
    }

    lua_pushlstring(L, buffer, out_len);
    free(buffer);
    return 1;
  }
}

static int l_shoco_version(lua_State *L) {
  lua_pushliteral(L, "lua-shoco 1.0");
  return 1;
}

static const luaL_Reg shoco_funcs[] = {
  {"compress", l_shoco_compress},
  {"decompress", l_shoco_decompress},
  {"_version", l_shoco_version},
  {NULL, NULL}
};

LUAMOD_API int luaopen_shoco(lua_State *L) {
  luaL_newlib(L, shoco_funcs);
  return 1;
}
