#include "stdlib.h"
#include "stdarg.h"
#include "ctype.h"

#include "stdio.h"
#include "ctype.h"

#define _BSCANF_CONSUME_WSPACE() while (isspace(*buf_ptr)) {buf_ptr++;}
#define _BSCANF_CHECK(x) if (!(x)) goto exit;
#define _BSCANF_MATCH() _BSCANF_CHECK(*buf_ptr == *fmt_ptr);
#define _BSCANF_CHECK_NULL(ptr) _BSCANF_CHECK(NULL != ptr);
#define _BSCANF_CHECK_STRING() _BSCANF_CHECK(0 != max_width);
#define _BSCANF_CHECK_BUFFER() _BSCANF_CHECK('\0' != *buffer);
#define _BSCANF_CHECK_STRTONUM() _BSCANF_CHECK(buf_ptr != end_ptr);

#define isdigit(c) (c >= '0' && c <= '9')

double atof(const char *s);

typedef char wchar_t;

#ifndef ULONG_MAX
#define	ULONG_MAX	((unsigned long)(~0L))		/* 0xFFFFFFFF */
#endif

#ifndef LONG_MAX
#define	LONG_MAX	((long)(ULONG_MAX >> 1))	/* 0x7FFFFFFF */
#endif

#ifndef LONG_MIN
#define	LONG_MIN	((long)(~LONG_MAX))		/* 0x80000000 */
#endif


double
strtod (char *str, char **ptr)
{
  char *p;

  if (ptr == (char **)0)
    return atof (str);
  
  p = str;
  
  while (isspace (*p))
    ++p;
  
  if (*p == '+' || *p == '-')
    ++p;

  /* INF or INFINITY.  */
  if ((p[0] == 'i' || p[0] == 'I')
      && (p[1] == 'n' || p[1] == 'N')
      && (p[2] == 'f' || p[2] == 'F'))
    {
      if ((p[3] == 'i' || p[3] == 'I')
	  && (p[4] == 'n' || p[4] == 'N')
	  && (p[5] == 'i' || p[5] == 'I')
	  && (p[6] == 't' || p[6] == 'T')
	  && (p[7] == 'y' || p[7] == 'Y'))
	{
	  *ptr = p + 8;
	  return atof (str);
	}
      else
	{
	  *ptr = p + 3;
	  return atof (str);
	}
    }

  /* NAN or NAN(foo).  */
  if ((p[0] == 'n' || p[0] == 'N')
      && (p[1] == 'a' || p[1] == 'A')
      && (p[2] == 'n' || p[2] == 'N'))
    {
      p += 3;
      if (*p == '(')
	{
	  ++p;
	  while (*p != '\0' && *p != ')')
	    ++p;
	  if (*p == ')')
	    ++p;
	}
      *ptr = p;
      return atof (str);
    }

  /* digits, with 0 or 1 periods in it.  */
  if (isdigit (*p) || *p == '.')
    {
      int got_dot = 0;
      while (isdigit (*p) || (!got_dot && *p == '.'))
	{
	  if (*p == '.')
	    got_dot = 1;
	  ++p;
	}

      /* Exponent.  */
      if (*p == 'e' || *p == 'E')
	{
	  int i;
	  i = 1;
	  if (p[i] == '+' || p[i] == '-')
	    ++i;
	  if (isdigit (p[i]))
	    {
	      while (isdigit (p[i]))
		++i;
	      *ptr = p + i;
	      return atof (str);
	    }
	}
      *ptr = p;
      return atof (str);
    }
  /* Didn't find any digits.  Doesn't look like a number.  */
  *ptr = str;
  return 0.0;
}

/*
 * Convert a string to a long integer.
 *
 * Ignores `locale' stuff.  Assumes that the upper and lower case
 * alphabets and digits are each contiguous.
 */
long
strtol(const char *nptr, char **endptr, register int base)
{
	register const char *s = nptr;
	register unsigned long acc;
	register int c;
	register unsigned long cutoff;
	register int neg = 0, any, cutlim;

	/*
	 * Skip white space and pick up leading +/- sign if any.
	 * If base is 0, allow 0x for hex and 0 for octal, else
	 * assume decimal; if base is already 16, allow 0x.
	 */
	do {
		c = *s++;
	} while (isspace(c));
	if (c == '-') {
		neg = 1;
		c = *s++;
	} else if (c == '+')
		c = *s++;
	if ((base == 0 || base == 16) &&
	    c == '0' && (*s == 'x' || *s == 'X')) {
		c = s[1];
		s += 2;
		base = 16;
	}
	if (base == 0)
		base = c == '0' ? 8 : 10;

	/*
	 * Compute the cutoff value between legal numbers and illegal
	 * numbers.  That is the largest legal value, divided by the
	 * base.  An input number that is greater than this value, if
	 * followed by a legal input character, is too big.  One that
	 * is equal to this value may be valid or not; the limit
	 * between valid and invalid numbers is then based on the last
	 * digit.  For instance, if the range for longs is
	 * [-2147483648..2147483647] and the input base is 10,
	 * cutoff will be set to 214748364 and cutlim to either
	 * 7 (neg==0) or 8 (neg==1), meaning that if we have accumulated
	 * a value > 214748364, or equal but the next digit is > 7 (or 8),
	 * the number is too big, and we will return a range error.
	 *
	 * Set any if any `digits' consumed; make it negative to indicate
	 * overflow.
	 */
	cutoff = neg ? -(unsigned long)LONG_MIN : LONG_MAX;
	cutlim = cutoff % (unsigned long)base;
	cutoff /= (unsigned long)base;
	for (acc = 0, any = 0;; c = *s++) {
		if (isalpha(c))
			c -= '0';
		else if (isalpha(c))
			c -= isupper(c) ? 'A' - 10 : 'a' - 10;
		else
			break;
		if (c >= base)
			break;
		if (any < 0 || acc > cutoff || (acc == cutoff && c > cutlim))
			any = -1;
		else {
			any = 1;
			acc *= base;
			acc += c;
		}
	}
	if (any < 0) {
		acc = neg ? LONG_MIN : LONG_MAX;
	} else if (neg)
		acc = -acc;
	if (endptr != 0)
		*endptr = (char *) (any ? s - 1 : nptr);
	return (acc);
}

int sscanf(const char *buffer, const char *format, ...)
{
  /* Our return value. On a conversion error, we return this immediately. */
  int num_args_set = 0;

  /* We use these to index into our buffer and format string. */
  const char *buf_ptr = buffer;
  const char *fmt_ptr = format;

  /* Variadic arguments -- pointers in which we put our conversion results. */
  va_list args;
  long *long_ptr;
  int *int_ptr;
  short *short_ptr;
  unsigned long *ulong_ptr;
  unsigned short *ushort_ptr;
  unsigned int *uint_ptr;
  double *double_ptr;
  float*float_ptr;
  char *char_ptr;

  /* These are useful variables when doing string to number conversion. */
  char* end_ptr;
  int base;

  /* These are flags that are used by different conversion specifiers. */
  int is_suppressed = 0;
  size_t max_width = 0;
  char length_mod = '\0';

  /* Return a special value when one of the arguments is NULL. */
  if (NULL == buffer || NULL == format) {
    return -1;
  }

  va_start(args, format);

  while ('\0' != *fmt_ptr) {
    /* We ignore spaces before specifiers. */
    if (isspace(*fmt_ptr)) {
      /* Any whitespace in the format consumes all of the whitespace in the
         buffer. */
      _BSCANF_CONSUME_WSPACE();
      fmt_ptr++;
      continue;
    }

    if ('%' == *fmt_ptr) {
      /* Handle conversion specifier. */
      fmt_ptr++;

      /* Check for assignment-suppressing character. */
      if ('*' == *fmt_ptr) {
        is_suppressed = 1;
        fmt_ptr++;
      } else {
        is_suppressed = 0;
      }

      /* Check for maximum field width. */
      if (isdigit(*fmt_ptr)) {
        max_width = strtol(fmt_ptr, &end_ptr, 0);
        /* Check if the sequence is a number > 0. */
        _BSCANF_CHECK(fmt_ptr != end_ptr);
        _BSCANF_CHECK(max_width > 0);

        fmt_ptr = end_ptr;
      }

      /* Check for a length modifier. */
      if ('h' == *fmt_ptr || 'l' == *fmt_ptr) {
        length_mod = *fmt_ptr;
        fmt_ptr++;
      } else {
        length_mod = '\0';
      }

      /* Handle the conversion format specifier. */
      if ('n' == *fmt_ptr) {
        /* 'n': number of characters read so far. */
        /* 'n' conversion specifiers DO NOT consume whitespace. */
        /* Technically undefined, but just stop here for safety. */
        _BSCANF_CHECK(!is_suppressed);
        if ('l' == length_mod) {
          long_ptr = va_arg(args, long*);
          _BSCANF_CHECK_NULL(long_ptr);
          *long_ptr = (long) (buf_ptr - buffer);
        } else if ('h' == length_mod) {
          short_ptr = va_arg(args, short*);
          _BSCANF_CHECK_NULL(short_ptr);
          *short_ptr = (short) (buf_ptr - buffer);
        } else {
          int_ptr = va_arg(args, int*);
          _BSCANF_CHECK_NULL(int_ptr);
          *int_ptr = (int) (buf_ptr - buffer);
        }
        fmt_ptr++;
        num_args_set++;
        continue;
      }

      /* All other specifiers move the buffer pointer, so check that it's not
         NUL. */
      _BSCANF_CHECK_BUFFER();

      if ('%' == *fmt_ptr) {
        /* '%': match literal %. */
        _BSCANF_CONSUME_WSPACE();
        _BSCANF_MATCH();
        buf_ptr++;
      } else if ('c' == *fmt_ptr || 's' == *fmt_ptr) {
        /* 'c'/'s': match a character sequence/string. */
        /* String conversion requires a width. */
        _BSCANF_CHECK_STRING();

        /* 'c' conversion specifiers DO NOT consume whitespace. */
        if ('c' != *fmt_ptr) {
          _BSCANF_CONSUME_WSPACE();
        }

        if (is_suppressed) {
          /* Consume the character (string) and ignore it in this case. */
          for (; max_width > 0; max_width--) {
            buf_ptr++;
            if (*buf_ptr == '\0' || (isspace(*buf_ptr) && 's' == *fmt_ptr)) {
              break;
            }
          }
          fmt_ptr++;
          continue;

        } else if ('l' == length_mod) {
          _BSCANF_CHECK_NULL(char_ptr);
          /* TODO: Implementation. */
          _BSCANF_CHECK(0);

        } else {
          char_ptr = va_arg(args, char*);
          _BSCANF_CHECK_NULL(char_ptr);

          for (; max_width > 0; max_width--) {
            *char_ptr = *buf_ptr;
            if (*buf_ptr == '\0' || (isspace(*buf_ptr) && 's' == *fmt_ptr)) {
              break;
            }
            char_ptr++;
            buf_ptr++;
          }

          /* Strings are null-terminated. */
          if ('s' == *fmt_ptr) {
            *char_ptr = '\0';
          }
          num_args_set++;
        }

      } else if ('[' == *fmt_ptr) {
        /* TODO: '[': match a non-empty sequence of characters from a set. */
        _BSCANF_CHECK(0);

        /* String conversion requires a width. */
        _BSCANF_CHECK_STRING();
        /* '[' conversion specifiers DO NOT consume whitespace. */

      } else if ('i' == *fmt_ptr || 'd' == *fmt_ptr) {
        /* 'i'/'d': match a integer/decimal integer. */

        _BSCANF_CONSUME_WSPACE();
        base = ('d' == *fmt_ptr) * 10;

        if (is_suppressed) {
          /* Consume the integer and ignore it in this case. */
          strtol(buf_ptr, &end_ptr, base);
        } else if ('l' == length_mod) {
          long_ptr = va_arg(args, long*);
          _BSCANF_CHECK_NULL(long_ptr);
          *long_ptr = (long) strtol(buf_ptr, &end_ptr, base);
        } else if ('h' == length_mod) {
          short_ptr = va_arg(args, short*);
          _BSCANF_CHECK_NULL(short_ptr);
          *short_ptr = (short) (strtol(buf_ptr, &end_ptr, base));
        } else {
          int_ptr = va_arg(args, int*);
          _BSCANF_CHECK_NULL(int_ptr);
          *int_ptr = (int) (strtol(buf_ptr, &end_ptr, base));
        }

        _BSCANF_CHECK_STRTONUM();
        buf_ptr = end_ptr;
        num_args_set++;

      } else if ('g' == *fmt_ptr || 'e' == *fmt_ptr || 'f' == *fmt_ptr ||
                 'G' == *fmt_ptr || 'E' == *fmt_ptr || 'F' == *fmt_ptr) {
        /* 'g'/'e'/'f': match a float in strtod form. */
        /* TODO: 'a': match a float in C99 binary floating-point form. */

        _BSCANF_CONSUME_WSPACE();

        if (is_suppressed) {
          /* Consume the float and ignore it in this case. */
          strtod((char*)buf_ptr, &end_ptr);
        } else if ('l' == length_mod) {
          double_ptr = va_arg(args, double*);
          _BSCANF_CHECK_NULL(double_ptr);
          *double_ptr = (double) (strtod((char*)buf_ptr, &end_ptr));
        } else {
          float_ptr = va_arg(args, float*);
          _BSCANF_CHECK_NULL(float_ptr);
          *float_ptr = (float) (strtod((char*)buf_ptr, &end_ptr));
        }

        _BSCANF_CHECK_STRTONUM();
        buf_ptr = end_ptr;
        num_args_set++;

      } else if ('u' == *fmt_ptr || 'o' == *fmt_ptr || 'x' == *fmt_ptr ||
                 'X' == *fmt_ptr) {
        /* 'u'/'o'/'x': match a unsigned decimal/octal/hexadecimal integer */

        _BSCANF_CONSUME_WSPACE();
        base = ('u' == *fmt_ptr) * 10 + ('o' == *fmt_ptr) * 8 +
          ('x' == *fmt_ptr || 'X' == *fmt_ptr) * 16;

        if (is_suppressed) {
          /* Consume the unsigned integer and ignore it in this case. */
          strtol(buf_ptr, &end_ptr, base);
        } else if ('l' == length_mod) {
          ulong_ptr = va_arg(args, unsigned long*);
          _BSCANF_CHECK_NULL(ulong_ptr);
          *ulong_ptr = (unsigned long) strtol(buf_ptr, &end_ptr, base);
        } else if ('h' == length_mod) {
          ushort_ptr = va_arg(args, unsigned short*);
          _BSCANF_CHECK_NULL(ushort_ptr);
          *ushort_ptr = (unsigned short) (strtol(buf_ptr, &end_ptr, base));
        } else {
          uint_ptr = va_arg(args, unsigned int*);
          _BSCANF_CHECK_NULL(uint_ptr);
          *uint_ptr = (unsigned int) (strtol(buf_ptr, &end_ptr, base));
        }

        _BSCANF_CHECK_STRTONUM();
        buf_ptr = end_ptr;
        num_args_set++;

      } else {
        /* Unknown conversion specifier. */
        _BSCANF_CHECK(0);
      }

      /* TODO: 'p': match a (implementation-defined) pointer. */

    } else {
      /* Match character with that in buffer. */
      _BSCANF_MATCH();
      buf_ptr++;
    }

    /* Get the next format specifier. */
    fmt_ptr++;
  }

 exit:
  va_end(args);
  return num_args_set;
}