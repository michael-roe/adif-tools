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

/* adif.c - convert comma-separated list to ADIF format */

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <getopt.h>

struct band_data {
  char *band_name;
  double band_start;
  double band_end;
};

#define N_BANDS 17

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
  {"2m", 144.0, 148.0},
  {"70cm", 420.0, 450.0},
  {"1.25cm", 24000.0, 24250.0}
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

struct submode_info {
  char *submode_name;
  char *mode_name;
};

static struct submode_info submodes[] = {
  {"JT65A", "JT65"},
  {"JT65B", "JT65"},
  {"JT65C", "JT65"},
  {"PSK31", "PSK"},
  {NULL, NULL},
};

struct submode_info *get_submode(char *mode)
{
struct submode_info *ptr;

  ptr = submodes;
  while (ptr->submode_name)
  {
    if (strcmp(mode, ptr->submode_name) == 0)
      return ptr;
    ptr++;
  }
  return (struct submode_info *) 0;
}

int dxcc_override(char *call)
{
  if (strcmp(call, "GB2ELH") == 0)
    return 279;
  else if (strcmp(call, "GB2GNL") == 0)
    return 279;
  else if (strcmp(call, "GB2LBN") == 0)
    return 279;
  else if (strcmp(call, "GB2LT") == 0)
    return 279;
  else if (strcmp(call, "GB2YLS") == 0)
    return 279;
  else if (strcmp(call, "GB0REL") == 0)
    return 265;
  else if (strncmp(call, "TOO/", 4) == 0)
    return -1;
  else 
    return 0;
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
struct submode_info *submode;
int dxcc;
char dxcc_str[4];
int linux_mode = 0;

  while ((c = getopt(argc, argv, "ls")) != -1)
  {
    switch (c)
    {
     case 'l':
       linux_mode = 1;
       break;
     case 's':
       enable_split = 0;
       break;
    }
  }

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

    if (fields[0] && (*fields[0]))
    {
      if (linux_mode)
      {
         if (strlen(fields[0]) != 10)
          fprintf(stderr, "Warning: date field has unexpected length (%s)\n",
            fields[0]);

         printf("<QSO_DATE:%d>%c%c%c%c%c%c%c%c", 8,
           fields[0][6], fields[0][7], fields[0][8], fields[0][9],
           fields[0][3], fields[0][4], fields[0][0], fields[0][1]);
      }
      else
      {
        if (strlen(fields[0]) != 8)
          fprintf(stderr, "Warning: date field has unexpected length\n");

        printf("<QSO_DATE:%zd>%s", strlen(fields[0]), fields[0]);
      }
    }

    if (fields[1] && (strlen(fields[1]) >= 5))
    {
      printf("<TIME_ON:4>%c%c%c%c", fields[1][0], fields[1][1], fields[1][3],
        fields[1][4]);
    }

    if (fields[2] && (*fields[2]))
    {
      if (enable_split && fields[3] && (*fields[3]) && (strtod(fields[3], NULL) != 0.0))
      {
        rx_band = find_band_name(strtod(fields[2], NULL));
        tx_band = find_band_name(strtod(fields[3], NULL));
        /*
         * Only print a BAND field if both transmit and receive frequencies
         * are within a band that has a name defined in the ADIF standard.
         * A split-frequency QSO where  FREQ_RX is out of band should not
         * have a BAND field, because that would imply that both RX and TX
         * were within the band.
         */
        if (rx_band && tx_band)
        {
          printf("<BAND:%zd>%s", strlen(tx_band), tx_band);
          if (strcmp(rx_band, tx_band) != 0)
            printf("<BAND_RX:%zd>%s", strlen(rx_band), rx_band);
        }

        printf("<FREQ_RX:%zd>%s", strlen(fields[2]), fields[2]);
        printf("<FREQ:%zd>%s", strlen(fields[3]), fields[3]);
      }
      else
      {
        tx_band = find_band_name(strtod(fields[2], NULL));
        if (tx_band)
        {
          printf("<BAND:%zd>%s", strlen(tx_band), tx_band); 
        }
        printf("<FREQ:%zd>%s", strlen(fields[2]), fields[2]);
      }
    }
    
    if (fields[4] && (*fields[4]))
    {
      submode = get_submode(fields[4]);
      if (submode)
      {
        printf("<MODE:%zd>%s", strlen(submode->mode_name), submode->mode_name);
        printf("<SUBMODE:%zd>%s", strlen(submode->submode_name),
          submode->submode_name);
      }
      else
        printf("<MODE:%zd>%s", strlen(fields[4]), fields[4]);
    }

    if (fields[5] && (*fields[5]))
    {
      printf("<CALL:%zd>%s", strlen(fields[5]), fields[5]);
      dxcc = dxcc_override(fields[5]);
      if (dxcc > 0)
      {
        snprintf(dxcc_str, 4, "%d", dxcc);
        printf("<DXCC:%zd>%s", strlen(dxcc_str), dxcc_str);
      }
      if (strncmp(fields[5], "Z6", 2) == 0)
      {
        printf("<REGION:2>KO");
      }
    }

    if (fields[6] && (*fields[6]))
      printf("<RST_SENT:%zd>%s", strlen(fields[6]), fields[6]);

    if (fields[7] && (*fields[7]))
      printf("<RST_RCVD:%zd>%s", strlen(fields[7]), fields[7]);

    if (dxcc < 0)
    {
      printf("<QSL_SENT:1>I");
      printf("<QSL_RCVD:1>I");
    }
    else if (fields[10] && (strcmp(fields[10], "1") == 0))
    {
      printf("<QSL_SENT:1>I");
      printf("<QSL_RCVD:1>I");
    }
    else
    {
      if (fields[8])
      {
        if (strcmp(fields[8], "1") == 0)
          printf("<QSL_SENT:1>Y");
        else
           printf("<QSL_SENT:1>N");
      }
      if (fields[9])
      {
        if (strcmp(fields[9], "1") == 0)
          printf("<QSL_RCVD:1>Y");
        else
          printf("<QSL_RCVD:1>N");
      }
    }
    /*
     * Field 11 can either be an IOTA reference or the field type, a colon, and
     * the value. Currently supported types: PROP
     */
    if (fields[11] && (*fields[11]))
    {
      if (index(fields[11], ':') == 0)
        printf("<IOTA:%zd>%s", strlen(fields[11]), fields[11]);
      else if (strncmp(fields[11], "PROP:", 5) == 0)
	printf("<PROP_MODE:%zd>%s", strlen(fields[11])-5, fields[11]+5);
    }

   if (fields[12] && (*fields[12]))
      printf("<GRIDSQUARE:%zd>%s", strlen(fields[12]), fields[12]);

   printf("<EOR>\n");
  }

  return 0;
}
