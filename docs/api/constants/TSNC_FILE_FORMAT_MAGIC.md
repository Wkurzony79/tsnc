[Intel(R) TSNC SDK Documentation](../../index.md) &gt; [Intel(R) TSNC SDK API reference](../index.md) &gt; [Constants](index.md) &gt; TSNC_FILE_FORMAT_MAGIC

# TSNC_FILE_FORMAT_MAGIC

The magic number to identify the TSNC file format.

This value is always the first 32bits of a valid Intel(R) TSNC file, and is checked by the loader to ensure that the data contained thereafter is likely to be a valid TSNC payload.

When viewed as an ASCII string the magic number says `TSNC`.

## Syntax

```c
#define TSNC_FILE_FORMAT_MAGIC (0x434e5354)
```


## Requirements

- Header: `host/tsnc_shared/tsnc_file_format.h`

## See also

- [`TSNC_FILE_FORMAT_CURRENT_VERSION`](TSNC_FILE_FORMAT_CURRENT_VERSION.md)
