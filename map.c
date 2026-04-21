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

#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <math.h>
#include <string.h>
#include <ctype.h>

struct band_data {
  char *band_name;
  unsigned long band_colour;
};

static char call[32];
static char grid[7];
static char band[4];

struct qso {
  char date[9];
  char time_on[5];
  char call[32];
  char grid[7];
  char band[7];
  char mode[5];
  float band_f;
};

#define N_QSO 5000
static struct qso *qsos[N_QSO];

static int n_qso = 0;

static FILE *csvfile = NULL;

static void do_field(char *typename, char *value)
{
  if (strcmp(typename, "CALL") == 0)
  {
    strncpy(qsos[n_qso]->call, value, 32);
  }
  else if (strcmp(typename, "QSO_DATE") == 0)
  {
    strncpy(qsos[n_qso]->date, value, 8);
  }
  else if (strcmp(typename, "TIME_ON") == 0)
  {
    strncpy(qsos[n_qso]->time_on, value, 4);
  }
  else if (strcmp(typename, "BAND") == 0)
  {
    strncpy(qsos[n_qso]->band, value, 5);

    if ((strlen(value) > 2) && (strcmp(value + strlen(value) - 2, "cm") == 0))
    {
      qsos[n_qso]->band_f = 0.01*atof(value);
    }
    else
    {
      qsos[n_qso]->band_f = atof(value);
    }
  }
  else if (strcmp(typename, "MODE") == 0)
  {
    strncpy(qsos[n_qso]->mode, value, 5);
  }
  else if (strcmp(typename, "GRIDSQUARE") == 0)
  {
    strncpy(qsos[n_qso]->grid, value, 6);
  } 
}

static void do_record()
{
  n_qso++;
}

static float last_band = 0;

static char last_region[3] = "  ";

static void kml_out(struct qso *q)
{
float lat;
float lon;

  if (q->band_f != last_band)
  {
    if (strcmp(last_region, "  ") != 0)
    {
      printf("</Folder>\n");
    }
    if (last_band != 0.0)
    {
      printf("</Folder>\n");
    }
    printf("<Folder>\n");
    if (fabsf(q->band_f - roundf(q->band_f)) < 0.001)
      printf("<name>%dM</name>\n", (int) q->band_f);
    else
      printf("<name>%dCM</name>\n", (int) roundf(100.0*q->band_f));
    strcpy(last_region, "  ");
  }
  last_band = q->band_f;

  if (q->grid[0] != '\0')
  {
    if (strncmp(q->grid, last_region, 2) != 0)
    {
      if (strcmp(last_region, "  ") != 0)
        printf("</Folder>\n");
      printf("<Folder>\n");
      printf("<name>%c%c</name>\n", q->grid[0], q->grid[1]);
      printf("<Region>\n");
      printf("<LatLonAltBox>\n");
      printf("<west>%f</west>\n", 20.0*(q->grid[0] - 'J'));
      printf("<east>%f</east>\n", 20.0*(q->grid[0] - 'J' + 1));
      printf("<south>%f</south>\n", 10.0*(q->grid[1] - 'J'));
      printf("<north>%f</north>\n", 10.0*(q->grid[1] - 'J' + 1));
      printf("</LatLonAltBox>\n");
      printf("<Lod>\n");
      printf("<minLodPixels>100</minLodPixels>\n");
      printf("<maxLodPixels>-1</maxLodPixels>\n");
      printf("</Lod>\n");
      printf("</Region>\n");

      strncpy(last_region, q->grid, 2);
    }
    lon = 20.0*(q->grid[0] - 'J') + 2.0*(q->grid[2] - '0');
    lat = 10.0*(q->grid[1] - 'J') + 1.0*(q->grid[3] - '0');
    if (strlen(q->grid) >= 6)
    {
      lon += toupper(q->grid[4] - 'A')/12.0 + 1.0/24.0;
      lat += toupper(q->grid[5] - 'A')/24.0 + 1.0/48.0;
    }
    printf("<Placemark>\n");
    printf("<name>%s</name>\n", q->call);
    printf("<styleUrl>#band%s</styleUrl>\n", q->band);
    printf("<TimeSpan>\n");
    printf("<begin>%c%c%c%c-%c%c-%c%cT%c%c:%c%c:00Z</begin>\n",
      q->date[0],
      q->date[1],
      q->date[2],
      q->date[3],
      q->date[4],
      q->date[5],
      q->date[6],
      q->date[7],
      q->time_on[0],
      q->time_on[1],
      q->time_on[2],
      q->time_on[3]);

    printf("</TimeSpan>\n");
    printf("<Point>\n");
    printf("<coordinates>%f, %f, 0</coordinates>\n",  lon, lat);
    printf("</Point>\n");
    printf("</Placemark>\n");

  if (csvfile)
    fprintf(csvfile, "%f, %f, %s, %s\n", lon, lat, q->call, q->band);
  }
}

static void start_record()
{
  qsos[n_qso] = (struct qso *) malloc(sizeof(struct qso));
  if (qsos[n_qso] == (struct qso *) 0)
  {
    fprintf(stderr, "malloc failed\n");
    return;
  }

  qsos[n_qso]->call[0] = '\0';
  qsos[n_qso]->date[0] = '\0';
  qsos[n_qso]->time_on[0] = '\0';
  qsos[n_qso]->band[0] = '\0';
  qsos[n_qso]->mode[0] = '\0';
  qsos[n_qso]->grid[0] = '\0';
  qsos[n_qso]->band_f = 0.0;
}

int qso_cmp(const void *x, const void *y)
{
int rc;
struct qso **a;
struct qso **b;

  a = (struct qso **) x;
  b = (struct qso **) y;

  if ((*a)->band_f < (*b)->band_f)
    return 1;

  if ((*a)->band_f > (*b)->band_f)
    return -1;

  return strcmp((*a)->grid, (*b)->grid);
}

#define N_BANDS 16

static struct band_data band_details[N_BANDS] =
  {
      {"160m", 0xff00ffff},
      {"80m", 0xff00ffff},
      {"60m", 0xff00ffff},
      {"40m", 0xff00ffff},
      {"30m", 0xff00ffff},
      {"20m", 0xff00ffff},
      {"17m", 0xff00ffff},
      {"15m", 0xff00ffff},
      {"10m", 0xff00ffff},
      {"6m", 0xff00ffff},
      {"4m", 0xff007fff},
      {"2m", 0xff00ffff},
      {"70cm", 0xff0000ff},
      {"23cm", 0xff00ffff},
      {"3cm", 0xff00ffff},
      {"1.25cm", 0xff00ffff}
}; 

int main(int argc, char **argv)
{
int c;
int typelen;
char typename[32];
int lenlen;
char fieldlen[12];
char field[256];
int i;
int len;

  csvfile = fopen("places.csv", "w");
  fprintf(csvfile, "X, Y, NAME, BAND\n");

  printf("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
  printf("<kml xmlns=\"http://www.opengis.net/kml/2.2\">\n");
  printf("<Document>\n");

  for (i=0; i<N_BANDS; i++)
  {
    printf("<Style id=\"band%s\">\n", band_details[i].band_name);
    printf("<IconStyle>\n");
    printf("<color>%lx</color>\n", band_details[i].band_colour);
    printf("</IconStyle>\n");
    printf("</Style>\n");
  }

  start_record();
  do
  {

  do
  {
    c = getchar();
  } while ((c != '<') && (c >= 0));

  typelen = 0;
  do
  {
    c = getchar();
    typename[typelen] = c;
    typelen++;
  } while ((c != ':') && (c != '>') && (c >= 0) && (typelen < 31));

  if (typelen > 0)
    typelen--;

  typename[typelen] = '\0';

  if (c == '>')
  {
    field[0] = '\0';
    if (strcmp(typename, "EOR") == 0)
     {
      do_record();
      start_record();
     }
  }
  else
  {
  lenlen = 0;
  do
  {
    c = getchar();
    fieldlen[lenlen] = c;
    lenlen++;
  } while ((c != '>') && (c >= 0) && (lenlen < 11));

  if (lenlen > 0)
    lenlen--;

  fieldlen[lenlen] = '\0';

  len = atoi(fieldlen);
  if (len > 255)
    len = 255;

  i = 0;
  do
  {
    c = getchar();
    field[i] = c;
    i++;
  } while ((c >= 0) && (i < len));

  field[len] = '\0';

  do_field(typename, field);
  }

  } while (c >= 0);

  qsort((void *) qsos, n_qso, sizeof(struct qso *), qso_cmp);

  for (i=0; i<n_qso; i++)
    kml_out(qsos[i]);

  if (strcmp(last_region, "  ") != 0)
    printf("</Folder>\n");

  if (last_band != 0)
    printf("</Folder>\n");

  printf("</Document>\n");
  printf("</kml>\n");

  fclose(csvfile);

  return 0;
}
