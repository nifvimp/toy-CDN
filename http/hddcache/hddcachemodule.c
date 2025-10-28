#define PY_SSIZE_T_CLEAN
#include "Python.h"
#include "hddcache.h"
#include "hddlrucache.h"
#include "bitmap.h"

#include <unistd.h>

#define IMAGE_NAME "cache.img"

// Initialization global
static int initialized = 0;

static PyObject *hddcache_cacheGet(PyObject *self, PyObject *args) {
  char *key;
  char *result;
  PyObject *py_result;
  /* Parse arguments */
  if (!PyArg_ParseTuple(args, "s", &key)) {
      return NULL;
  }
  /* Call the cache_get function */
  Py_ssize_t len;
  result = cache_get(key, (size_t*) &len);
  if (!result) {
      Py_RETURN_NONE;
  }
  /* Wrap result with PyObject */
  py_result = PyBytes_FromStringAndSize(result, len);
  /* Free the memory allocated by cache_get */
  free(result);
  return py_result;
}

static PyObject *hddcache_cachePut(PyObject *self, PyObject *args) {
  char *key;
  char *val;
  Py_ssize_t len;
  int ret;
  /* Parse arguments */
  if (!PyArg_ParseTuple(args, "sy#", &key, &val, &len)) {
      return NULL;
  }
  ret = cache_put(key, val, (size_t) len);
  if (ret == 0) {
      Py_RETURN_TRUE;
  } else {
      Py_RETURN_FALSE;
  }
}

static PyObject *hddcache_cachePop(PyObject *self, PyObject *args) {
  char *key;
  int ret;
  /* Parse arguments */
  if (!PyArg_ParseTuple(args, "s", &key)) {
      return NULL;
  }
  ret = cache_pop(key);
      if (ret == 0) {
      Py_RETURN_TRUE;
  } else {
      Py_RETURN_FALSE;
  }
}

static PyMethodDef HddCacheMethods[] = {
  {"cacheGet", hddcache_cacheGet, METH_VARARGS, "Get content from cache."},
  {"cachePut", hddcache_cachePut, METH_VARARGS, "Put content to cache."},
  {"cachePop", hddcache_cachePop, METH_VARARGS, "Remove content from cache."},
  {NULL, NULL, 0, NULL}        /* Sentinel */
};

static PyModuleDef hddcachemodule = {
  PyModuleDef_HEAD_INIT,
  "hddcache",    /* name of module */
  NULL,          /* module documentation, may be NULL */
  -1,            /* size of per-interpreter state of the module,
                    or -1 if the module keeps state in global variables. */
  HddCacheMethods
};

PyMODINIT_FUNC PyInit_hddcache(void) {
  PyObject *module = PyModule_Create(&hddcachemodule);
  if (!initialized) {
      cache_init("cache.img");
      initialized = 1;
  }
  Py_AtExit(cache_free);
  return module;
}
