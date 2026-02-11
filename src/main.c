// @file main.c

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#define SO_STR_IMPL
// @include <so/str.h>
#include <so/str.h>

#define CTL_BUILDPATH "CTL_BUILDPATH"
#define CTL_HEADERPATH "CTL_HEADERPATH"

#define CTL_SYM_SIG_HASH "__CTL_SIG_HASH_"
#define CTL_SYM_UID "__CTL_UID_"
#define CTL_SYM_SPLIT "%"
#define CTL_SYM_SPLIT_ESCAPE CTL_SYM_SPLIT CTL_SYM_SPLIT
#define CTL_SYM_WRITE "CTL_WRITE"
#define CTL_SYM_TEMPLDEF "TEMPLDEF"
#define CTL_SYM_ENDTEMPL "ENDTEMPL"
#define CTL_SYM_TEMPLDEF_HEADER "__TEMPLDEF_HEADER"

#define CTL_TMP_C_PATH ".ctl_tmp.c"
#define CTL_TMP_SO_PATH ".ctl_tmp.so"

#define CTL_CMD_COMPILE "cc -shared -fPIC -o %s %s"

// @enum ctl_err_t
typedef enum {
  CTL_ERR_OK,
  CTL_ERR_NO_ARGS,
  CTL_ERR_NO_FILE,
  CTL_ERR_NO_WRITE,
  CTL_ERR_UNCLOSED_CODE,
  CTL_ERR_NO_COMPILE,
  __CTL_ERR__COUNT,
} ctl_err_t;

// @enum ctl_mode_t
typedef enum {
  CTL_MODE_HEADER,
  CTL_MODE_MODULE,
  __CTL_MODE__COUNT,
} ctl_mode_t;

// @func ctl_error_str
void ctl_error_str(ctl_err_t err) {
  switch (err) {
    case CTL_ERR_OK:
      break;
    case CTL_ERR_NO_ARGS:
      fprintf(stderr, "Usage: ctl -h <templ_path> (HEADER), ctl -o <templ_path> (MODULE)\n");
      break;
    case CTL_ERR_NO_FILE:
      fprintf(stderr, "Error: No file found!\n");
      break;
    case CTL_ERR_NO_WRITE:
      fprintf(stderr, "Error: Can't write to file!\n");
      break;
    case CTL_ERR_UNCLOSED_CODE:
      fprintf(stderr, "Error: Unclosed code block!\n");
      break;
    case CTL_ERR_NO_COMPILE:
      fprintf(stderr, "Error: Failed to compile!\n");
      break;
    case __CTL_ERR__COUNT:
      break;
  }
}

// @func ctl_sig_hash
size_t ctl_sig_hash(char *str, size_t len) {
  size_t hash = 5381;
  size_t i = 0;
  while (i < len) {
    unsigned char c = (unsigned) str[i];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      i++;
      continue;
    }
    hash = ((hash << 5) + hash) + c;
    i++;
  }
  return hash;
}

// @func ctl_render
ctl_err_t ctl_render(ctl_mode_t mode, str_t *out, char *content, char **uid) {
  size_t len = strlen(content);
  size_t set = 0;
  size_t is_code = 0;
  size_t is_templ = 0;
  size_t hash = 0;
  for (size_t i = 0; i < len; i++) {
    if (content[i] == *CTL_SYM_SPLIT) {
      // ignore escaped CTL_SYM_SPLIT
      if (i + 1 < len && content[i + 1] == *CTL_SYM_SPLIT) {
        i += 1;
        continue;
      }
      if (is_code) {
        for (size_t j = 0; j < i - set; j++) {
          if (strncmp(content + set + j, CTL_SYM_TEMPLDEF, strlen(CTL_SYM_TEMPLDEF)) == 0) {
            is_templ = 1;
            hash = ctl_sig_hash(content + set, i - set);
            bool is_arg = false;
            bool is_uid = false;
            size_t uid_set = 0;
            for (size_t k = j; k < i - set; k++) {
              char c = content[set + k];
              if (c == '(') {
                is_arg = true;
              }
              if (is_arg && isalpha(c)) {
                is_uid = true;
                is_arg = false;
                uid_set = k;
              }
              if (is_uid && (!isalpha(c) && !isdigit(c))) {
                is_uid = false;
                *uid = strndup(content + set + uid_set, k - uid_set);
                break;
              }
            }
          }
          if (strncmp(content + set + j, CTL_SYM_ENDTEMPL, strlen(CTL_SYM_ENDTEMPL)) == 0) {
            is_templ = 0;
          }
        }
        if (mode == CTL_MODE_MODULE) {
          str_append_len(out, content + set, i - set);
          str_append(out, "\n");
        }
        if (mode == CTL_MODE_HEADER && is_templ == 1) {
          is_templ = 0;
          str_t templdef = STR_NULL;
          str_append_len(&templdef, content + set, i - set);
          str_append(&templdef, "\n");
          str_repall(&templdef, CTL_SYM_TEMPLDEF, CTL_SYM_TEMPLDEF_HEADER);
          str_concat(out, templdef);
          str_free(&templdef);
        }
      }
      else {
        const size_t STRING_LIMIT = 4095;
        size_t str_len = i - set;
        size_t rem_len = str_len;
        size_t hex_len = 0;
        size_t idx = 0;
        while (rem_len > 0) {
          if (rem_len > STRING_LIMIT) {
            hex_len = STRING_LIMIT;
          }
          else {
            hex_len = str_len - idx;
          }
          rem_len -= hex_len;
          str_t hex = STR_NULL;
          str_append_len(&hex, content + set + idx, hex_len);
          str_repall(&hex, CTL_SYM_SPLIT_ESCAPE, CTL_SYM_SPLIT);
          str_to_hex(&hex);
          if (mode == CTL_MODE_MODULE && is_templ == 1) {
            str_append(out, CTL_SYM_WRITE "(\"");
            str_concat(out, hex);
            str_append(out, "\")\n");
          }
          str_free(&hex);
          idx += hex_len;
        }
      }
      is_code = !is_code;
      set = i + 1;
    }
  }
  str_t meta = STR_NULL;
  str_append(&meta, "#include <dlfcn.h>\n");
  str_append(&meta, "#include <so/ctl.h>\n");
  str_appendf(&meta, "const char " CTL_SYM_UID "%s[] = \"%s\";\n", *uid, *uid);
  str_appendf(&meta, "const size_t " CTL_SYM_SIG_HASH "%s = %ld;\n", *uid, hash);
  str_concat(&meta, *out);
  str_free(out);
  *out = STR_NULL;
  str_concat(out, meta);
  str_free(&meta);
  if (is_code) {
    return CTL_ERR_UNCLOSED_CODE;
  }
  else {
    const size_t STRING_LIMIT = 4095;
    size_t str_len = len - set;
    size_t rem_len = str_len;
    size_t hex_len = 0;
    size_t idx = 0;
    while (rem_len > 0) {
      if (rem_len > STRING_LIMIT) {
        hex_len = STRING_LIMIT;
      }
      else {
        hex_len = str_len - idx;
      }
      rem_len -= hex_len;
      str_t hex = STR_NULL;
      str_append_len(&hex, content + set + idx, hex_len);
      str_repall(&hex, CTL_SYM_SPLIT_ESCAPE, CTL_SYM_SPLIT);
      str_to_hex(&hex);
      if (mode == CTL_MODE_MODULE && is_templ == 1) {
        str_append(out, CTL_SYM_WRITE "(\"");
        str_concat(out, hex);
        str_append(out, "\")\n");
      }
      str_free(&hex);
      idx += hex_len;
    }
  }
  str_repall(out, CTL_SYM_SPLIT_ESCAPE, CTL_SYM_SPLIT);
  return CTL_ERR_OK;
}

// @func ctl_file_read
ctl_err_t ctl_file_read(char **content, const char *filename) {
  FILE *fp = fopen(filename, "r");
  if (fp == NULL) {
    return CTL_ERR_NO_FILE;
  }
  fseek(fp, 0, SEEK_END);
  size_t len = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  *content = calloc(len + 1, sizeof(char));
  fread(*content, sizeof(char), len, fp);
  (*content)[len] = '\0';
  fclose(fp);
  return CTL_ERR_OK;
}

// @func ctl_file_read_binary
ctl_err_t ctl_file_read_binary(char **binary, size_t *len, const char *filename) {
  FILE *fp = fopen(filename, "rb");
  if (fp == NULL) {
    return CTL_ERR_NO_FILE;
  }
  fseek(fp, 0, SEEK_END);
  *len = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  *binary = calloc(*len, sizeof(char));
  fread(*binary, sizeof(char), *len, fp);
  fclose(fp);
  return CTL_ERR_OK;
}

// @func ctl_file_write
ctl_err_t ctl_file_write(const char *content, size_t len, const char *filename) {
  FILE *fp = fopen(filename, "w");
  if (fp == NULL) {
    return CTL_ERR_NO_FILE;
  }
  if (fwrite(content, sizeof(char), len, fp) != len) {
    return CTL_ERR_NO_WRITE;
  }
  fclose(fp);
  return CTL_ERR_OK;
}

// @func ctl_compile_file
ctl_err_t ctl_compile_file(ctl_mode_t mode, char *filepath, char **uid) {
  ctl_err_t err;
  char *content = NULL;
  err = ctl_file_read(&content, filepath);
  if (err != CTL_ERR_OK) {
    ctl_error_str(err);
    return err;
  }
  str_t template = STR_NULL;
  err = ctl_render(mode, &template, content, uid);
  free(content);
  if (err != CTL_ERR_OK || *uid == NULL) {
    str_free(&template);
    ctl_error_str(err);
    return err;
  }
  switch (mode) {
    case CTL_MODE_HEADER: {
      char *path = getenv(CTL_HEADERPATH);
      if (path == NULL) {
        path = "./";
      }
      str_t filename = STR_NULL;
      str_appendf(&filename, "%s%s.h", path, *uid);
      ctl_file_write((char *) str_get(&template), str_len(&template), (char *) str_get(&filename));
      str_free(&filename);
      str_free(&template);
      return CTL_ERR_OK;
    }
    case CTL_MODE_MODULE: {
      err = ctl_file_write(str_get(&template), str_len(&template), CTL_TMP_C_PATH);
      str_free(&template);
      char cmd[500];
      snprintf(cmd, sizeof(cmd), CTL_CMD_COMPILE, CTL_TMP_SO_PATH, CTL_TMP_C_PATH);
      int rc = system(cmd);
      remove(CTL_TMP_C_PATH);
      if (rc != 0) {
        err = CTL_ERR_NO_COMPILE;
        ctl_error_str(err);
        return err;
      }
      char *binary = NULL;
      size_t len = 0;
      err = ctl_file_read_binary(&binary, &len, CTL_TMP_SO_PATH);
      remove(CTL_TMP_SO_PATH);
      if (err != CTL_ERR_OK) {
        ctl_error_str(err);
        return err;
      }
      char *path = getenv(CTL_BUILDPATH);
      if (path == NULL) {
        path = "./";
      }
      str_t filename = STR_NULL;
      str_appendf(&filename, "%s%s.so", path, *uid);
      ctl_file_write(binary, len, (char *) str_get(&filename));
      str_free(&filename);
      free(binary);
      return CTL_ERR_OK;
    }
    case __CTL_MODE__COUNT:
      break;
  }
  return CTL_ERR_OK;
}

// @func main
int main(int argc, char **argv) {
  if (argc <= 1) {
    return CTL_ERR_NO_ARGS;
  }
  char *headerpath = getenv(CTL_HEADERPATH);
  char *buildpath = getenv(CTL_BUILDPATH);
  fprintf(stdout, "[ctl] Compiling templates...\n .HEADERPATH = '%s'\n .BUILDPATH = '%s'\n", headerpath ? headerpath : "./", buildpath ? buildpath : "./");
  ctl_err_t err = CTL_ERR_OK;
  for (size_t i = 1; i < (size_t) argc; i++) {
    char *filepath = argv[i];
    ctl_err_t header_err = CTL_ERR_OK;
    char *uid = NULL;
    if ((header_err = ctl_compile_file(CTL_MODE_HEADER, filepath, &uid)) != CTL_ERR_OK) {
      err = header_err;
    }
    if (uid) {
      free(uid);
    }
    uid = NULL;
    ctl_err_t module_err = CTL_ERR_OK;
    if ((module_err = ctl_compile_file(CTL_MODE_MODULE, filepath, &uid)) != CTL_ERR_OK) {
      err = module_err;
    }
    fprintf(stdout, "-- compile '%s' | %s [%s]\n", uid, filepath, header_err == CTL_ERR_OK && module_err == CTL_ERR_OK ? "OK" : "FAILED");
    if (uid) {
      free(uid);
    }
  }
  return err;
}
