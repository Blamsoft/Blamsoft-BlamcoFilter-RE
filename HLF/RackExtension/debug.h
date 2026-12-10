#define BLAM_MALLOC 0
#define BLAM_DEBUG 0
#define CONST_DOUBLE_TYPE const TJBox_UInt64
#define TABLE_DOUBLE_TYPE TJBox_UInt64

#if BLAM_MALLOC
#define MALLOC(arg) _aligned_malloc(arg, alignment)
#else
#define MALLOC(arg) malloc(arg)
#endif

#if BLAM_DEBUG
void SetupDebug(void);
void WriteDebug(const char *s, ...);
#else
#define SetupDebug()
#define WriteDebug(...)
#endif
