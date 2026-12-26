// Copyright (C) 2026 yam lynn
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License
// as published by the Free Software Foundation,
// either version 3 of the License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty
// of MERCHANTIBILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program. if not, see <https://www.gnu.org/licenses/>
 
#include <stdlib.h>
#include <time.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"

void cdata_clear(struct cdata *cdata)
{
	memset(cdata->chart_name, 0, MAXBUF);
	memset(cdata->city, 0, MAXBUF);
	memset(cdata->country, 0, MAXBUF);
	memset(cdata->state, 0, MAXBUF);
}

void ecst_init(double *planet[], double *se)
{
	for (int ipl = SE_MERCURY; ipl <= SE_PLUTO; ++ipl)
		planet[ipl][RET_INIT] = 0;
	se[E_INIT] = 0;
}

void house_idx(struct cdata *cdata, struct ui *ui, int h)
{
	for (int i = 0; i < 11; ++i)
	{
		if (ui->hsys[i] == h)
		{
			cdata->hidx = i;
			break;
		}
	}
}

void planet_init(double *planet[], int cc, struct pxx **pxx)
{
	double *new[] = {
		pxx[cc]->dsun, pxx[cc]->dmoon,
		pxx[cc]->dmerc, pxx[cc]->dven,
		pxx[cc]->dmars, pxx[cc]->djup,
		pxx[cc]->dsat, pxx[cc]->dura,
		pxx[cc]->dnep, pxx[cc]->dplu,
		pxx[cc]->dmnod, pxx[cc]->dtnod,
		pxx[cc]->dasc, pxx[cc]->dmc,
		pxx[cc]->ddsc, pxx[cc]->dic,
		pxx[cc]->dfor, pxx[cc]->ddai,
		pxx[cc]->dnec, pxx[cc]->deros,
		pxx[cc]->dcou, pxx[cc]->dvic,
		pxx[cc]->dnem,
		
		pxx[cc]->dfix[0], pxx[cc]->dfix[1],
		pxx[cc]->dfix[2], pxx[cc]->dfix[3],
		pxx[cc]->dfix[4], pxx[cc]->dfix[5],
		pxx[cc]->dfix[6], pxx[cc]->dfix[7],
		pxx[cc]->dfix[8], pxx[cc]->dfix[9],
		pxx[cc]->dfix[10], pxx[cc]->dfix[11],
		pxx[cc]->dfix[12], pxx[cc]->dfix[13],
		pxx[cc]->dfix[14], pxx[cc]->dfix[15],
		pxx[cc]->dfix[16], pxx[cc]->dfix[17],
		pxx[cc]->dfix[18], pxx[cc]->dfix[19],
		pxx[cc]->dfix[20], pxx[cc]->dfix[21],
		pxx[cc]->dfix[22], pxx[cc]->dfix[23],
		pxx[cc]->dfix[24], pxx[cc]->dfix[25],
		pxx[cc]->dfix[26], pxx[cc]->dfix[27],
		pxx[cc]->dfix[28], pxx[cc]->dfix[29],
		pxx[cc]->dfix[30], pxx[cc]->dfix[31], 
		pxx[cc]->dfix[32] };
	memcpy(planet, new, sizeof(new));
}

void zxx_init(int *zodiac[])
{ /* element, ruler, exalt, triplicity d,n,c,
	bound 0-4, decan 0-2, detri, fall */
	
	const int ari[] = 
	{ FIRE, SE_MARS, SE_SUN, SE_SUN,
	SE_JUPITER, SE_SATURN, SE_JUPITER, SE_VENUS,
	SE_MERCURY, SE_MARS, SE_SATURN, SE_MARS,
	SE_SUN, SE_VENUS, SE_VENUS, SE_SATURN };

	const int tau[] = 
	{ EARTH, SE_VENUS, SE_MOON, SE_VENUS,
	SE_MOON, SE_MARS, SE_VENUS, SE_MERCURY,
	SE_JUPITER, SE_SATURN, SE_MARS, SE_MERCURY,
	SE_MOON, SE_SATURN, SE_MARS, EMPTY };
	
	const int gem[] =
	{ AIR, SE_MERCURY, EMPTY, SE_SATURN,
	SE_MERCURY, SE_JUPITER, SE_MERCURY, SE_JUPITER,
	SE_VENUS, SE_MARS, SE_SATURN, SE_JUPITER,
	SE_MARS, SE_SUN, SE_JUPITER, EMPTY };

	const int can[] = 
	{ WATER, SE_MOON, SE_JUPITER, SE_VENUS,
	SE_MARS, SE_MOON, SE_MARS, SE_VENUS,
	SE_MERCURY, SE_JUPITER, SE_SATURN, SE_VENUS,
	SE_MERCURY, SE_MOON, SE_SATURN, SE_MARS };
	
	const int leo[] =
	{ FIRE, SE_SUN, EMPTY, SE_SUN,
	SE_JUPITER, SE_SATURN, SE_JUPITER, SE_VENUS,
	SE_SATURN, SE_MERCURY, SE_MARS, SE_SATURN,
	SE_JUPITER, SE_MARS, SE_SATURN, EMPTY };
	
	const int vir[] =
	{ EARTH, SE_MERCURY, SE_MERCURY, SE_VENUS,
	SE_MOON, SE_MARS, SE_MERCURY, SE_VENUS,
	SE_JUPITER, SE_MARS, SE_SATURN, SE_SUN,
	SE_VENUS, SE_MERCURY, SE_JUPITER, SE_VENUS };
	
	const int lib[] = 
	{ AIR, SE_VENUS, SE_SATURN, SE_SATURN,
	SE_MERCURY, SE_JUPITER, SE_SATURN, SE_MERCURY,
	SE_JUPITER, SE_VENUS, SE_MARS, SE_MOON,
	SE_SATURN, SE_JUPITER, SE_MARS, SE_SUN };
	
	const int sco[] =
	{ WATER, SE_MARS, EMPTY, SE_VENUS,
	SE_MARS, SE_MOON, SE_MARS, SE_VENUS,
	SE_MERCURY, SE_JUPITER, SE_SATURN, SE_MARS,
	SE_SUN, SE_VENUS, SE_VENUS, SE_MOON };
	
	const int sag[] =
	{ FIRE, SE_JUPITER, EMPTY, SE_SUN,
	SE_JUPITER, SE_SATURN, SE_JUPITER, SE_VENUS,
	SE_MERCURY, SE_SATURN, SE_MARS, SE_MERCURY,
	SE_MOON, SE_SATURN, SE_MERCURY, EMPTY };
	
	const int cap[] =
	{ EARTH, SE_SATURN, SE_MARS, SE_VENUS,
	SE_MOON, SE_MARS, SE_MERCURY, SE_JUPITER,
	SE_VENUS, SE_SATURN, SE_MARS, SE_JUPITER,
	SE_MARS, SE_SUN, SE_MOON, SE_JUPITER };
	
	const int aqu[] =
	{ AIR, SE_SATURN, EMPTY, SE_SATURN,
	SE_MERCURY, SE_JUPITER, SE_MERCURY, SE_VENUS,
	SE_JUPITER, SE_MARS, SE_SATURN, SE_VENUS,
	SE_MERCURY, SE_MOON, SE_SUN, EMPTY };
	
	const int pis[] =
	{ WATER, SE_JUPITER, SE_VENUS, SE_VENUS,
	SE_MARS, SE_MOON, SE_VENUS, SE_JUPITER,
	SE_MERCURY, SE_MARS, SE_SATURN, SE_SATURN,
	SE_JUPITER, SE_MARS, SE_MERCURY, SE_MERCURY }; 
	
	const int *zodia[] = {
	ari, tau, gem, can,
	leo, vir, lib, sco,
	sag, cap, aqu, pis};

	int d, z;
	for (z = ARI; z < ZMAX; ++z)
		for(d = ELEMENT; d <= FALL; ++d)
			zodiac[z][d] = zodia[z][d];
}

static void sep_deg_min(double **planet)
{
	for (int ipl = SE_SUN; ipl < MAX_PL; ++ipl)
	{
		planet[ipl][SIGN] = (int)planet[ipl][LONG] / 30;
		planet[ipl][DEGREE] = (int)planet[ipl][LONG] % 30;
		planet[ipl][MIN] = (int)((planet[ipl][LONG] - (int)planet[ipl][LONG]) * 60);
		
		if (ipl < MAX_OW)
		{
			planet[ipl][DOD_SIGN] = (int)planet[ipl][DOD] / 30;
			planet[ipl][DOD_DEGREE] = (int)planet[ipl][DOD] % 30;
			planet[ipl][DOD_MIN] = (int)((planet[ipl][DOD] - (int)planet[ipl][DOD]) * 60);
			
			planet[ipl][ANT_SIGN] = (int)planet[ipl][ANT] / 30;
			planet[ipl][ANT_DEGREE] = (int)planet[ipl][ANT] % 30;
			planet[ipl][ANT_MIN] = (int)((planet[ipl][ANT] - (int)planet[ipl][ANT]) * 60);
			
			planet[ipl][CANT_SIGN] = (int)planet[ipl][CANT] / 30;
			planet[ipl][CANT_DEGREE] = (int)planet[ipl][CANT] % 30;
			planet[ipl][CANT_MIN] = (int)((planet[ipl][CANT] - (int)planet[ipl][CANT]) * 60);
		}
		
		if (ipl <= SE_PLUTO)
		{
			planet[ipl][DEGREE_S] = planet[ipl][LONG_S];
			planet[ipl][MIN_S] = (fabs(planet[ipl][LONG_S] - (int)planet[ipl][LONG_S]) * 60);
			if (planet[ipl][LONG_S] < 0)
				planet[ipl][DEGREE_S] *= -1;
		}

	}
}

static void cusp_init(struct cdata *cdata, struct pxx *pxx)
{
	double ascmc[10];
	int iret;
	
	iret = swe_houses_ex(cdata->jd_ut, 0, cdata->dlat, cdata->dlon,
	'W', cdata->sign_cusp, ascmc);
	if (iret < 0)
		ERR_EXIT("ERR: swe_houses_ex failure");
		
	iret = swe_houses_ex(cdata->jd_ut, 0, cdata->dlat, cdata->dlon,
	cdata->hsys, cdata->cusp, ascmc);
	if (iret < 0)
		ERR_EXIT("ERR: swe_houses_ex failure");
		
	// calculates ic/mc and fills struct members
	pxx->dasc[LONG] = ascmc[0];
	pxx->dmc[LONG] = ascmc[1];
	
	pxx->ddsc[LONG] = (ascmc[0] + 180);
	norm360(&pxx->ddsc[LONG]);
	
	pxx->dic[LONG] = (ascmc[1] + 180);
	norm360(&pxx->dic[LONG]);
	
	cdata->anchor = cdata->cusp[0];
	if (cdata->hsys == 'M')
		cdata->anchor = pxx->dasc[LONG];
}

void twelfth_part(double **planet)
{
	int c = MAX_OW;
	for (int i = 0; i < c; ++i)
	{
		double dd = planet[i][DEGREE] + planet[i][MIN] / 60.0;
		double sign_cusp = floor(planet[i][LONG] / 30) * 30; 
		planet[i][DOD] = sign_cusp + (12 * dd);
		norm360(&planet[i][DOD]);
	}
}

void antiscia(double **planet)
{
	int c = MAX_OW;
	for (int i = 0; i < c; ++i)
	{
		planet[i][ANT] = fmod(180.0 - planet[i][LONG], 360);
		if (planet[i][ANT] < 0)
			planet[i][ANT] += 360;
		planet[i][CANT] = fmod(360.0 - planet[i][LONG], 360);
		if (planet[i][CANT] < 0)
			planet[i][CANT] += 360;
	}
}

void pxx_init(struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet)
{
	int iflag = SEFLG_SWIEPH | SEFLG_SPEED;
	int ipl, iret;
	double xx[6];
	char serr[AS_MAXCH];

	calculate_utc(cdata);
	weekday_check(cdata);

	cdata->jd_ut = swe_julday(cdata->utc_year, cdata->utc_mon, 
	cdata->utc_mday, cdata->utc_hour, cdata->gflag);
	
	for (ipl = SE_SUN; ipl <= SE_TRUE_NODE; ipl++)
	{
		iret = swe_calc_ut(cdata->jd_ut, ipl, iflag, xx, serr);
		if (iret < 0) 
			ERR_EXIT("ERR: swe_calc_ut failure");
			
		planet[ipl][LONG] = xx[LONG];
		planet[ipl][LAT] = xx[LAT];
		planet[ipl][DIST] = xx[DIST];
		planet[ipl][LONG_S] = xx[LONG_S];
		planet[ipl][LAT_S] = xx[LAT_S];
		planet[ipl][DIST_S] = xx[DIST_S];
	}
	
	for (int i = PLLIM; i < MAX_PL; ++i)
	{
		char sn[128];
		snprintf(sn, sizeof sn, "%s", ui->sym.pl_sym[i]);
		
		iret = swe_fixstar2_ut(sn, cdata->jd_ut, SEFLG_SWIEPH, xx, serr);
		if (iret < 0)
			ERR_EXIT("ERR: swe_fixstar2_ut failure");
		
		planet[i][LONG] = xx[0];
	}
	
	// turn mean node into south node
	planet[SE_MEAN_NODE][LONG] = (planet[SE_TRUE_NODE][LONG] + 180);
	norm360(&planet[SE_MEAN_NODE][LONG]);

	retro_station(cdata->jd_ut, planet);
	
	eclipse(cdata->jd_ut, cdata->le, cdata->se);
	
	cusp_init(cdata, pxx);

	lots(pxx);
	
	sep_deg_min(planet);
	
	twelfth_part(planet);
	antiscia(planet);

	// moonphase
	double elongation = pxx->dmoon[LONG] - pxx->dsun[LONG];
	
	norm360(&elongation);
		
	int phase = (int)(elongation / 45);
	if (phase > 7)
		phase = 7;
	cdata->moonphase = phase;
}

void new_chart(struct cdata *cdata, struct pxx *pxx, struct ui *ui, double **planet, int **zodiac)
{
	set_timezone(cdata->timezone);
	
	house_idx(cdata, ui, cdata->hsys);
	pxx_init(cdata, pxx, ui, planet);
	draw_chart(ui->main_win, cdata, pxx, ui, planet);
	cc_data(ui->main_win, cdata, ui);

	if (ui->left_trig > 0)
	{
		left_table(cdata, pxx, ui, planet, zodiac);
		show_panel(ui->left_panel);
	}
	if (ui->right_trig > 0)
	{
		right_table(cdata, ui, planet);
		show_panel(ui->right_panel);
	}	
}
