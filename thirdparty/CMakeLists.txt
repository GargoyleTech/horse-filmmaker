# Third-party dependencies compiled from source

# -----------------------------------------------------------------------------
# bzip2 (static, /MT)
# -----------------------------------------------------------------------------
file(GLOB BZIP2_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/bzip2/*.c")
add_library(bzip2 STATIC ${BZIP2_SOURCES})
sfm_configure_source_target(bzip2)
target_include_directories(bzip2 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/bzip2")
target_compile_definitions(bzip2 PRIVATE _LIB STRICT)

# -----------------------------------------------------------------------------
# jpeglib (static, /MT)
# -----------------------------------------------------------------------------
file(GLOB JPEGLIB_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/jpeglib/*.c")
add_library(jpeglib STATIC ${JPEGLIB_SOURCES})
sfm_configure_source_target(jpeglib)
target_include_directories(jpeglib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/jpeglib/include" "${CMAKE_CURRENT_SOURCE_DIR}/jpeglib")
target_compile_definitions(jpeglib PRIVATE _LIB STRICT)

# -----------------------------------------------------------------------------
# python27.dll (shared, /MD)
# -----------------------------------------------------------------------------
set(PY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/python27")
set(PYTHON27_SOURCES
    "${PY_ROOT}/Modules/getbuildinfo.c"
    "${PY_ROOT}/Modules/_bisectmodule.c"
    "${PY_ROOT}/Modules/_codecsmodule.c"
    "${PY_ROOT}/Modules/_collectionsmodule.c"
    "${PY_ROOT}/Modules/_csv.c"
    "${PY_ROOT}/Modules/_functoolsmodule.c"
    "${PY_ROOT}/Modules/_heapqmodule.c"
    "${PY_ROOT}/Modules/_hotshot.c"
    "${PY_ROOT}/Modules/_json.c"
    "${PY_ROOT}/Modules/_localemodule.c"
    "${PY_ROOT}/Modules/_lsprof.c"
    "${PY_ROOT}/Modules/_math.c"
    "${PY_ROOT}/Modules/_randommodule.c"
    "${PY_ROOT}/Modules/_sre.c"
    "${PY_ROOT}/Modules/_struct.c"
    "${PY_ROOT}/Modules/_weakref.c"
    "${PY_ROOT}/Modules/arraymodule.c"
    "${PY_ROOT}/Modules/audioop.c"
    "${PY_ROOT}/Modules/binascii.c"
    "${PY_ROOT}/Modules/cmathmodule.c"
    "${PY_ROOT}/Modules/cPickle.c"
    "${PY_ROOT}/Modules/cStringIO.c"
    "${PY_ROOT}/Modules/datetimemodule.c"
    "${PY_ROOT}/Modules/errnomodule.c"
    "${PY_ROOT}/Modules/future_builtins.c"
    "${PY_ROOT}/Modules/gcmodule.c"
    "${PY_ROOT}/Modules/imageop.c"
    "${PY_ROOT}/Modules/itertoolsmodule.c"
    "${PY_ROOT}/Modules/main.c"
    "${PY_ROOT}/Modules/mathmodule.c"
    "${PY_ROOT}/Modules/md5.c"
    "${PY_ROOT}/Modules/md5module.c"
    "${PY_ROOT}/Modules/mmapmodule.c"
    "${PY_ROOT}/Modules/operator.c"
    "${PY_ROOT}/Modules/parsermodule.c"
    "${PY_ROOT}/Modules/posixmodule.c"
    "${PY_ROOT}/Modules/rotatingtree.c"
    "${PY_ROOT}/Modules/sha256module.c"
    "${PY_ROOT}/Modules/sha512module.c"
    "${PY_ROOT}/Modules/shamodule.c"
    "${PY_ROOT}/Modules/signalmodule.c"
    "${PY_ROOT}/Modules/stropmodule.c"
    "${PY_ROOT}/Modules/symtablemodule.c"
    "${PY_ROOT}/Modules/threadmodule.c"
    "${PY_ROOT}/Modules/timemodule.c"
    "${PY_ROOT}/Modules/xxsubtype.c"
    "${PY_ROOT}/Modules/zipimport.c"
    "${PY_ROOT}/Modules/zlibmodule.c"
    "${PY_ROOT}/Modules/zlib/adler32.c"
    "${PY_ROOT}/Modules/zlib/compress.c"
    "${PY_ROOT}/Modules/zlib/crc32.c"
    "${PY_ROOT}/Modules/zlib/deflate.c"
    "${PY_ROOT}/Modules/zlib/gzio.c"
    "${PY_ROOT}/Modules/zlib/infback.c"
    "${PY_ROOT}/Modules/zlib/inffast.c"
    "${PY_ROOT}/Modules/zlib/inflate.c"
    "${PY_ROOT}/Modules/zlib/inftrees.c"
    "${PY_ROOT}/Modules/zlib/trees.c"
    "${PY_ROOT}/Modules/zlib/uncompr.c"
    "${PY_ROOT}/Modules/zlib/zutil.c"
    "${PY_ROOT}/Modules/cjkcodecs/_codecs_cn.c"
    "${PY_ROOT}/Modules/cjkcodecs/_codecs_hk.c"
    "${PY_ROOT}/Modules/cjkcodecs/_codecs_iso2022.c"
    "${PY_ROOT}/Modules/cjkcodecs/_codecs_jp.c"
    "${PY_ROOT}/Modules/cjkcodecs/_codecs_kr.c"
    "${PY_ROOT}/Modules/cjkcodecs/_codecs_tw.c"
    "${PY_ROOT}/Modules/cjkcodecs/multibytecodec.c"
    "${PY_ROOT}/Modules/_io/_iomodule.c"
    "${PY_ROOT}/Modules/_io/bufferedio.c"
    "${PY_ROOT}/Modules/_io/bytesio.c"
    "${PY_ROOT}/Modules/_io/fileio.c"
    "${PY_ROOT}/Modules/_io/iobase.c"
    "${PY_ROOT}/Modules/_io/stringio.c"
    "${PY_ROOT}/Modules/_io/textio.c"
    "${PY_ROOT}/Objects/abstract.c"
    "${PY_ROOT}/Objects/boolobject.c"
    "${PY_ROOT}/Objects/bufferobject.c"
    "${PY_ROOT}/Objects/bytes_methods.c"
    "${PY_ROOT}/Objects/bytearrayobject.c"
    "${PY_ROOT}/Objects/capsule.c"
    "${PY_ROOT}/Objects/cellobject.c"
    "${PY_ROOT}/Objects/classobject.c"
    "${PY_ROOT}/Objects/cobject.c"
    "${PY_ROOT}/Objects/codeobject.c"
    "${PY_ROOT}/Objects/complexobject.c"
    "${PY_ROOT}/Objects/descrobject.c"
    "${PY_ROOT}/Objects/dictobject.c"
    "${PY_ROOT}/Objects/enumobject.c"
    "${PY_ROOT}/Objects/exceptions.c"
    "${PY_ROOT}/Objects/fileobject.c"
    "${PY_ROOT}/Objects/floatobject.c"
    "${PY_ROOT}/Objects/frameobject.c"
    "${PY_ROOT}/Objects/funcobject.c"
    "${PY_ROOT}/Objects/genobject.c"
    "${PY_ROOT}/Objects/intobject.c"
    "${PY_ROOT}/Objects/iterobject.c"
    "${PY_ROOT}/Objects/listobject.c"
    "${PY_ROOT}/Objects/longobject.c"
    "${PY_ROOT}/Objects/memoryobject.c"
    "${PY_ROOT}/Objects/methodobject.c"
    "${PY_ROOT}/Objects/moduleobject.c"
    "${PY_ROOT}/Objects/object.c"
    "${PY_ROOT}/Objects/obmalloc.c"
    "${PY_ROOT}/Objects/rangeobject.c"
    "${PY_ROOT}/Objects/setobject.c"
    "${PY_ROOT}/Objects/sliceobject.c"
    "${PY_ROOT}/Objects/stringobject.c"
    "${PY_ROOT}/Objects/structseq.c"
    "${PY_ROOT}/Objects/tupleobject.c"
    "${PY_ROOT}/Objects/typeobject.c"
    "${PY_ROOT}/Objects/unicodectype.c"
    "${PY_ROOT}/Objects/unicodeobject.c"
    "${PY_ROOT}/Objects/weakrefobject.c"
    "${PY_ROOT}/Parser/acceler.c"
    "${PY_ROOT}/Parser/bitset.c"
    "${PY_ROOT}/Parser/firstsets.c"
    "${PY_ROOT}/Parser/grammar.c"
    "${PY_ROOT}/Parser/grammar1.c"
    "${PY_ROOT}/Parser/listnode.c"
    "${PY_ROOT}/Parser/metagrammar.c"
    "${PY_ROOT}/Parser/myreadline.c"
    "${PY_ROOT}/Parser/node.c"
    "${PY_ROOT}/Parser/parser.c"
    "${PY_ROOT}/Parser/parsetok.c"
    "${PY_ROOT}/Parser/tokenizer.c"
    "${PY_ROOT}/PC/_subprocess.c"
    "${PY_ROOT}/PC/_winreg.c"
    "${PY_ROOT}/PC/config.c"
    "${PY_ROOT}/PC/dl_nt.c"
    "${PY_ROOT}/PC/getpathp.c"
    "${PY_ROOT}/PC/import_nt.c"
    "${PY_ROOT}/PC/msvcrtmodule.c"
    "${PY_ROOT}/Python/_warnings.c"
    "${PY_ROOT}/Python/asdl.c"
    "${PY_ROOT}/Python/ast.c"
    "${PY_ROOT}/Python/bltinmodule.c"
    "${PY_ROOT}/Python/ceval.c"
    "${PY_ROOT}/Python/codecs.c"
    "${PY_ROOT}/Python/compile.c"
    "${PY_ROOT}/Python/dtoa.c"
    "${PY_ROOT}/Python/dynload_win.c"
    "${PY_ROOT}/Python/errors.c"
    "${PY_ROOT}/Python/formatter_string.c"
    "${PY_ROOT}/Python/formatter_unicode.c"
    "${PY_ROOT}/Python/frozen.c"
    "${PY_ROOT}/Python/future.c"
    "${PY_ROOT}/Python/getargs.c"
    "${PY_ROOT}/Python/getcompiler.c"
    "${PY_ROOT}/Python/getcopyright.c"
    "${PY_ROOT}/Python/getopt.c"
    "${PY_ROOT}/Python/getplatform.c"
    "${PY_ROOT}/Python/getversion.c"
    "${PY_ROOT}/Python/graminit.c"
    "${PY_ROOT}/Python/import.c"
    "${PY_ROOT}/Python/importdl.c"
    "${PY_ROOT}/Python/marshal.c"
    "${PY_ROOT}/Python/modsupport.c"
    "${PY_ROOT}/Python/mysnprintf.c"
    "${PY_ROOT}/Python/mystrtoul.c"
    "${PY_ROOT}/Python/peephole.c"
    "${PY_ROOT}/Python/pyarena.c"
    "${PY_ROOT}/Python/pyctype.c"
    "${PY_ROOT}/Python/pyfpe.c"
    "${PY_ROOT}/Python/pymath.c"
    "${PY_ROOT}/Python/pystate.c"
    "${PY_ROOT}/Python/pystrcmp.c"
    "${PY_ROOT}/Python/pystrtod.c"
    "${PY_ROOT}/Python/Python-ast.c"
    "${PY_ROOT}/Python/pythonrun.c"
    "${PY_ROOT}/Python/random.c"
    "${PY_ROOT}/Python/structmember.c"
    "${PY_ROOT}/Python/symtable.c"
    "${PY_ROOT}/Python/sysmodule.c"
    "${PY_ROOT}/Python/thread.c"
    "${PY_ROOT}/Python/traceback.c"
)

add_library(python27 SHARED ${PYTHON27_SOURCES})
set_target_properties(python27 PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
    OUTPUT_NAME python27
)
target_include_directories(python27 PUBLIC "${PY_ROOT}/Include" "${PY_ROOT}/PC")
target_include_directories(python27 PRIVATE "${PY_ROOT}/Python" "${PY_ROOT}/Modules/zlib")
target_compile_definitions(python27 PRIVATE
    WIN32
    _WIN64
    NDEBUG
    _USRDLL
    Py_BUILD_CORE
    Py_ENABLE_SHARED
    _CRT_SECURE_NO_WARNINGS
    _CRT_NONSTDC_NO_WARNINGS
)
target_compile_options(python27 PRIVATE /O2 /W0)
target_link_libraries(python27 PRIVATE kernel32 advapi32 user32 shell32)

# -----------------------------------------------------------------------------
# _ctypes.pyd (shared, /MD)
# -----------------------------------------------------------------------------
add_library(_ctypes SHARED
    "${PY_ROOT}/Modules/_ctypes/_ctypes.c"
    "${PY_ROOT}/Modules/_ctypes/callbacks.c"
    "${PY_ROOT}/Modules/_ctypes/callproc.c"
    "${PY_ROOT}/Modules/_ctypes/cfield.c"
    "${PY_ROOT}/Modules/_ctypes/libffi_msvc/ffi.c"
    "${PY_ROOT}/Modules/_ctypes/malloc_closure.c"
    "${PY_ROOT}/Modules/_ctypes/libffi_msvc/prep_cif.c"
    "${PY_ROOT}/Modules/_ctypes/stgdict.c"
    "${PY_ROOT}/Modules/_ctypes/libffi_msvc/win64.asm"
)
set_target_properties(_ctypes PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
    OUTPUT_NAME _ctypes
    SUFFIX ".pyd"
)
target_include_directories(_ctypes PRIVATE "${PY_ROOT}/Include" "${PY_ROOT}/PC" "${PY_ROOT}/Modules/_ctypes/libffi_msvc")
target_compile_definitions(_ctypes PRIVATE
    WIN32
    _WIN64
    NDEBUG
    _CRT_SECURE_NO_WARNINGS
    _CRT_NONSTDC_NO_WARNINGS
)
target_compile_options(_ctypes PRIVATE $<$<COMPILE_LANGUAGE:C>:/O2 /W0>)
target_link_options(_ctypes PRIVATE /EXPORT:DllGetClassObject,PRIVATE /EXPORT:DllCanUnloadNow,PRIVATE)
target_link_libraries(_ctypes PRIVATE python27 ole32 oleaut32 user32 uuid)
