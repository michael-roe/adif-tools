/*-
 * Copyright (c) 2013 Michael Roe
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/* cabrillo.c - convert comma-separated list to Cabrillo format */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>

struct band_data {
  char *band_name;
  double band_start;
  double band_end;
};

#define N_BANDS 15

struct band_data bands[N_BANDS] = {
  {"2190m", 0.136, 0.137},
  {"560m", 0.501, 0.504},
  {"160m", 1.8, 2.0},
  {"80m", 3.5, 4.0},
  {"60m", 5.102, 5.404},
  {"40m", 7.0, 7.3},
  {"30m", 10.0, 10.15},
  {"20m", 14.0, 14.35},
  {"17m", 18.068, 18.168},
  {"15m", 21.0, 21.45},
  {"12m", 24.890, 24.99},
  {"10m", 28.0, 29.7},
  {"6m", 50.0, 54.0},
  {"4m", 70.0, 71.0},
  {"2m", 144.0, 148.0}
};

char *find_band_name(double f)
{
int i;

  i = 0;
  while (i < N_BANDS)
  {
    if ((bands[i].band_start <= f) && (f <= bands[i].band_end))
      return bands[i].band_name;
    else
      i++;
  }

  return (char *) 0;
}

int main(int argc, char **argv)
{
char buff[1024];
char *fields[16];
char *cp;
int field;
int len;
int i;
int c;
int enable_split = 1;
char *rx_band;
char *tx_band;
char *my_exchange = (char *) 0;
int serial = 0;
int linux_mode = 0;
int gridsquare = 0;

  while ((c = getopt(argc, argv, "glx:s")) != -1)
  {
    switch (c)
    {
     case 'g':
       gridsquare = 1;
     case 'l':
       linux_mode = 1;
     case 's':
       enable_split = 0;
       break;
     case 'x':
       my_exchange = malloc(strlen(optarg) + 1);
       if (my_exchange == (char *) 0)
         return -1;
       strcpy(my_exchange, optarg);
       break;
    }
  }

  printf("START-OF-LOG: 3.0\n");
  printf("CALLSIGN: M0GXM\n");

  while (fgets(buff, 1024, stdin) > 0)
  {
    for (i=0; i<16; i++)
      fields[i] = (char *) 0;

    len = strlen(buff);
    if (buff[len - 1] == '\n')
    {
      buff[len - 1] = '\0';
      len--;
    }

    cp = buff;
    field = 0;
    while (cp && (*cp != '\0'))
    {
      while (*cp == ' ')
        cp++;

      if (*cp == '"')
      {
        cp++;
        fields[field] = cp;
        field++;
        cp++;
        cp = index(cp, '"');
        if (cp)
        {
          *cp = '\0';
          cp++;
          if (*cp == ',')
            cp++;
        }
      }
      else
      {
        fields[field] = cp;
        field++; 
        cp = index(cp, ',');
        if (cp)
        {
          *cp = '\0';
          cp++;
        }
      }
    }

    /*
     * Reduce the date and time in the first field to just a date
     *
     */

    if (fields[0])
    {
      cp = index(fields[0], ' ');
      if (cp)
        *cp = '\0';
    }

    /*
     * Reduce the date and time in the second field to just a time.
     */

    if (fields[1])
    {
      cp = index(fields[1], ' ');
      if (cp)
        fields[1] = cp + 1;
    }

#if 0
    for (i=0; i<16; i++)
      if (fields[i])
        printf("%d - %s\n", i, fields[i]);
#endif

    printf("QSO:");
    if (fields[2])
      printf(" %5d", (int) (1000.0 * atof(fields[2]) + 0.5));

    if (strcmp(fields[4], "SSB") == 0)
      printf(" PH");
    else if (strcmp(fields[4], "CW") == 0)
      printf(" CW");
    else
      printf(" RY");

    printf(" ");

    if (linux_mode)
    {
      putchar(fields[0][6]);
      putchar(fields[0][7]);
      putchar(fields[0][8]);
      putchar(fields[0][9]);
      putchar('-');
      putchar(fields[0][3]);
      putchar(fields[0][4]);
      putchar('-');
      putchar(fields[0][0]);
      putchar(fields[0][1]);
    }
    else
    {
    for (i=0; i<4; i++)
      printf("%c", fields[0][i]);
    printf("-");
    for (i=4; i<6; i++)
      printf("%c", fields[0][i]);
    printf("-");
    for (i=6; i<8; i++)
      printf("%c", fields[0][i]);
    }

    printf(" %c%c%c%c", fields[1][0], fields[1][1], fields[1][3], fields[1][4]);

    printf(" %-13s", "M0GXM");

    printf(" %-3s", fields[6]);

    if (my_exchange)
    {
      printf(" %-6s", my_exchange);
    }
    else
    {
      serial++;
      printf(" %03d   ", serial);
    }

    printf(" %-13s", fields[5]);

    printf(" %-3s", fields[7]);

    if (gridsquare)
    {
      printf(" %s", fields[12]);
    }
    printf("\n");

  }

  printf("END-OF-LOG:\n");

  return 0;
}


