// Copyright (C) 2026-2027 yam lynn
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

#include <math.h>
#include <unistd.h>
#include "swephexp.h"
#include "astro.h"
#include "ui.h"
#include "lmt.h"

void enanosleep(unsigned int ms)
{
	struct timespec ts;
	ts.tv_sec = ms / 1000;
	ts.tv_nsec = (ms % 1000) * 1000000;
	nanosleep(&ts, NULL);
}

void set_timezone(char *timezone)
{
	if (setenv("TZ", timezone, 1) != 0)
		ERR_EXIT("ERR: set_timezone()");
	tzset();
}

void set_localtime(struct cdata *cdata)
{	
	time_t now = time(NULL);
	struct tm gt = {0};
		
	localtime_r(&now, &gt);
	
	cdata->year = gt.tm_year+1900;
	cdata->mon = gt.tm_mon + 1;
	cdata->mday = gt.tm_mday;
	cdata->hour = gt.tm_hour;
	cdata->min = gt.tm_min;
	cdata->sec = gt.tm_sec;
	cdata->wday = gt.tm_wday;
	cdata->isdst = gt.tm_isdst;
}

int time_format(int th)
{
	if (th == 0)
		th = 12;
	if (th > 12)
		th -= 12;
	return th;
}

void weekday_check(struct cdata *cdata)
{
	struct tm gt = {0};
	
	gt.tm_year = cdata->year - 1900;
	gt.tm_mon = cdata->mon - 1;
	gt.tm_mday = cdata->mday;
	gt.tm_hour = cdata->hour;
	gt.tm_min = cdata->min;
	gt.tm_sec = cdata->sec;
	
	mktime(&gt);
	cdata->wday = gt.tm_wday;
}

int sect(struct pxx *pxx)
{
	int sect = 0;
	double dist = pxx->dsun[LONG] - pxx->dasc[LONG];
	
	norm360(&dist);
	
	return sect = (dist > 180.0) ? DAY_SECT : NIGHT_SECT;
}

static double calc_lot(int chart_sect, double asc, double l0, double l1)
{
	double lot = (chart_sect == DAY_SECT) ? l0 - l1 : l1 - l0;
	norm360(&lot);
		
	double calc = asc + lot;
	norm360(&calc);
	
	return calc;
}

void lots(struct pxx *pxx)
{
	int chart_sect = sect(pxx);

	pxx->dfor[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->dmoon[LONG], pxx->dsun[LONG]);
	pxx->ddai[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->dsun[LONG], pxx->dmoon[LONG]);
	pxx->dnec[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->dfor[LONG], pxx->dmerc[LONG]);
	pxx->deros[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->dven[LONG], pxx->ddai[LONG]);
	pxx->dcou[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->dfor[LONG], pxx->dmars[LONG]);
	pxx->dvic[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->djup[LONG], pxx->ddai[LONG]);
	pxx->dnem[LONG] = calc_lot(chart_sect, pxx->dasc[LONG], pxx->dfor[LONG], pxx->dsat[LONG]);
}

static intmax_t cal_sec(const struct tm *tm)
{
	intmax_t year = (intmax_t)tm->tm_year + 1900;
	intmax_t prev = year - 1;
	intmax_t days = 365 * prev + prev / 4 - prev / 100 + prev / 400;
	
	for (int month = 0; month < tm->tm_mon; ++month)
		days += daycount(month, tm->tm_year);
		
	days += tm->tm_mday - 1;
	
	return days * 86400 + (intmax_t)tm->tm_hour * 3600 + (intmax_t)tm->tm_min * 60 + tm->tm_sec;
}

static int lmt_check(const struct cdata *cdata, const struct lmt *rule)
{
    if (cdata->year != rule->year)
        return cdata->year < rule->year;

    if (cdata->mon != rule->mon)
        return cdata->mon < rule->mon;

    if (cdata->mday != rule->mday)
        return cdata->mday < rule->mday;

    if (cdata->hour != rule->hour)
        return cdata->hour < rule->hour;

    if (cdata->min != rule->min)
        return cdata->min < rule->min;

    return cdata->sec < rule->sec;
}

static int is_lmt_date(const struct cdata *cdata)
{
    for (size_t i = 0; i < sizeof(dates) / sizeof(dates[0]); ++i)
    {
        if (strcmp(cdata->timezone, dates[i].timezone) == 0)
			return lmt_check(cdata, &dates[i]);
    }
    return 0;
}

void calculate_utc(struct cdata *cdata)
{
	struct tm tm_in = {0};
	tm_in.tm_year = cdata->year - 1900;
	tm_in.tm_mon = cdata->mon - 1;
	tm_in.tm_mday = cdata->mday;
	tm_in.tm_hour = cdata->hour;
	tm_in.tm_min = cdata->min;
	tm_in.tm_sec = cdata->sec;
	tm_in.tm_isdst = -1;
	
	time_t t = mktime(&tm_in);
	cdata->isdst = tm_in.tm_isdst;
	if (cdata->dt == TRUE)
	{
		cdata->isdst = !cdata->isdst;
		tm_in.tm_isdst = cdata->isdst;
		t = mktime(&tm_in);
	}
	
	cdata->lt = FALSE;
	if (is_lmt_date(cdata))
	{
		struct tm tm_utc;
		gmtime_r(&t, &tm_utc);
		
		intmax_t gmtoff = cal_sec(&tm_in) - cal_sec(&tm_utc);
			
		// 240 seconds per degree of longitude
		int offset = (int)lround(cdata->dlon * 240.0);
		t += (time_t)(gmtoff - offset);
		cdata->lt = TRUE;
	}
	
	struct tm tm_utc;
	gmtime_r(&t, &tm_utc);
	
	cdata->utc_hour = tm_utc.tm_hour + tm_utc.tm_min / 60.0 + tm_utc.tm_sec / 3600.0;
	
	cdata->utc_year = tm_utc.tm_year + 1900;
	cdata->utc_mon = tm_utc.tm_mon + 1;
	cdata->utc_mday = tm_utc.tm_mday;
	
	intmax_t offset_sec = cal_sec(&tm_in) - cal_sec(&tm_utc);
	int offset_min = (int)lround((double)offset_sec / 60.0);
	int magnitude = offset_min < 0 ? -offset_min : offset_min;
	
	cdata->utc_hour_offset = magnitude / 60;
	cdata->utc_min_offset = magnitude % 60;
}

void gregjul(struct cdata *cdata, int flag)
{
	if ((flag == SE_JUL_CAL && cdata->year >= 1582) || (flag == SE_GREG_CAL && cdata->year < 1582))
		cdata->gtog = TRUE;
	else
		cdata->gtog = FALSE;
	cdata->gflag = flag;
}

void cpt(struct cdata *cdata, struct tm *temp, time_t *t, bool x)
{
	if (x == IN)
	{
		temp->tm_year = cdata->year - 1900;
		temp->tm_mon = cdata->mon - 1;
		temp->tm_mday = cdata->mday;
		temp->tm_hour = cdata->hour;
		temp->tm_min = cdata->min;
		temp->tm_sec = cdata->sec;
		temp->tm_isdst = cdata->isdst;
		
		*t = mktime(temp);
	}
	else if (x == OUT)
	{	
		struct tm *result = localtime(t);
		if(!result)
			return;
		cdata->year = result->tm_year + 1900;
		cdata->mon = result->tm_mon + 1;
		cdata->mday = result->tm_mday;
		cdata->hour = result->tm_hour;
		cdata->min = result->tm_min;
		cdata->sec = result->tm_sec;
		cdata->isdst = result->tm_isdst;
		cdata->wday = result->tm_wday;
	}
}

static int speed_sign(double speed)
{
	if (speed > 0.0)
		return 1;
	if (speed < 0.0)
		return -1;
	return 0;
}

static void find_station(double jd_start, double initial_speed, int direction, int ipl, double *offset, double *jd, double *longitude)
{
	const double coarse = 2.0;
	const double fine = 0.1;
	
	double jd_ut = jd_start;
	int iflag = SEFLG_SWIEPH | SEFLG_SPEED;
	double xx[6];
	char serr[AS_MAXCH];
	double speed = initial_speed;
	
	int initial_sign = speed_sign(initial_speed);
	if (initial_sign == 0)
		return;
		
	while (speed_sign(speed) == initial_sign)
	{
		jd_ut += direction * coarse;
		swe_calc_ut(jd_ut, ipl, iflag, xx, serr);
		speed = xx[LONG_S];
	} 
		
	while (speed_sign(speed) != initial_sign)
	{
		jd_ut -= direction * fine;
		swe_calc_ut(jd_ut, ipl, iflag, xx, serr);
		speed = xx[LONG_S];
	} 
	
	*offset = jd_ut - jd_start;
	*jd = jd_ut;
	*longitude = xx[LONG];
}

void retro_station(double jd_ut, double *planet[])
{
	const int station = 7;
	
	for (int ipl = SE_MERCURY; ipl <= SE_PLUTO; ipl++)
	{
		if (planet[ipl][NEXT_JUL] - jd_ut > JUL_SEC ||
		planet[ipl][PREV_JUL] - jd_ut < -JUL_SEC)
		{
			planet[ipl][NEXT_S] = planet[ipl][NEXT_JUL] - jd_ut;
			planet[ipl][PREV_S] = planet[ipl][PREV_JUL] - jd_ut;
		}
		
		if (planet[ipl][NEXT_S] <= 0.0 || planet[ipl][PREV_S] >= 0.0)
			planet[ipl][RET_INIT] = 0;
		
		if (planet[ipl][RET_INIT] < 0.5)
		{
			find_station(jd_ut, planet[ipl][LONG_S], +1, ipl, &planet[ipl][NEXT_S], &planet[ipl][NEXT_JUL], &planet[ipl][NEXT_Z]);
			find_station(jd_ut, planet[ipl][LONG_S], -1, ipl, &planet[ipl][PREV_S], &planet[ipl][PREV_JUL], &planet[ipl][PREV_Z]);
			planet[ipl][RET_INIT] = 1;
		}
	
		const int is_retro = planet[ipl][LONG_S] <= 0.0;
		
		planet[ipl][RETRO] = is_retro ? 1.0 : 0.0;
		
		if (planet[ipl][NEXT_S] <= station)
			planet[ipl][STATION] = is_retro ? STATION_D : STATION_R;
		else
			planet[ipl][STATION] = 0.0;
	}
}

void eclipse(double jd_ut, double *luna_eclipse, double *sol_eclipse)
{
	int iflag = SEFLG_SWIEPH;
	double tret[10];
	double xx[6];
	char serr[AS_MAXCH];
	
	if (sol_eclipse[E_INIT] > 0)
	{
		sol_eclipse[EN_JUL] = sol_eclipse[EN_FJUL] - jd_ut;
		sol_eclipse[EP_JUL] = jd_ut - sol_eclipse[EP_FJUL];
		
		luna_eclipse[EN_JUL] = luna_eclipse[EN_FJUL] - jd_ut;
		luna_eclipse[EP_JUL] = jd_ut - luna_eclipse[EP_FJUL];
	}
	
	if (sol_eclipse[EN_JUL] < JUL_SEC || luna_eclipse[EN_JUL] < JUL_SEC ||
	sol_eclipse[EP_JUL] < JUL_SEC || luna_eclipse[EP_JUL] < JUL_SEC)
		sol_eclipse[E_INIT] = 0.0;
		
	if (sol_eclipse[E_INIT] < 0.5)
	{
		swe_sol_eclipse_when_glob(jd_ut, iflag, 0, tret, NEXT_E, serr);
		swe_calc_ut(tret[0], SE_SUN, iflag, xx, serr);
		sol_eclipse[EN_JUL] = tret[0] - jd_ut;
		sol_eclipse[EN_FJUL] = tret[0];
		sol_eclipse[EN_SIGN] = ((int)xx[LONG] / 30);
		
		swe_sol_eclipse_when_glob(jd_ut, iflag, 0, tret, PREV_E, serr);
		swe_calc_ut(tret[0], SE_SUN, iflag, xx, serr);
		sol_eclipse[EP_JUL] = jd_ut - tret[0];
		sol_eclipse[EP_FJUL] = tret[0];
		sol_eclipse[EP_SIGN] = ((int)xx[LONG] / 30);
		
		swe_lun_eclipse_when(jd_ut, iflag, 0, tret, NEXT_E, serr);
		swe_calc_ut(tret[0], SE_MOON, iflag, xx, serr);
		luna_eclipse[EN_JUL] = tret[0] - jd_ut;
		luna_eclipse[EN_FJUL] = tret[0];
		luna_eclipse[EN_SIGN] = ((int)xx[LONG] / 30);
		
		swe_lun_eclipse_when(jd_ut, iflag, 0, tret, PREV_E, serr);
		swe_calc_ut(tret[0], SE_MOON, iflag, xx, serr);
		luna_eclipse[EP_JUL] = jd_ut - tret[0];
		luna_eclipse[EP_FJUL] = tret[0];
		luna_eclipse[EP_SIGN] = ((int)xx[LONG] / 30);
		
		sol_eclipse[E_INIT] = 1.0;
	}
}

static void calc_return(struct cdata *cdata, double base_degree)
{
	struct tm temp = {0};
	time_t t = 0;

	cpt(cdata, &temp, &t, IN);
	
	int iflag = SEFLG_SWIEPH;
	double xx[6];
	char serr[AS_MAXCH];
	double diff;
	
	for(;;)
	{
		calculate_utc(cdata);
	
		double jd_ut = swe_julday(cdata->utc_year, cdata->utc_mon, 
		cdata->utc_mday, cdata->utc_hour, cdata->gflag);
	
		swe_calc_ut(jd_ut, SE_SUN, iflag, xx, serr);
			
		diff = base_degree - xx[LONG];
		
		time_t step = 
			fabs(diff) > 2.0 ? 86400 :
			fabs(diff) > 0.5 ? 21600 :
			fabs(diff) > 0.1 ? 3600 :
			fabs(diff) > 0.002 ? 60 : 1;
			
		t+= (diff > 0.0 ? step : -step);
		
		cpt(cdata, &temp, &t, OUT);
		
		if (fabs(diff) < JUL_SEC)
			break;
	}
}

struct fperiod {
	double jd_ut;
	int year;
	int mon;
	int mday;
	int hour;
};

static void cp_period(struct fperiod *period, struct cdata *cdata, int c)
{
	period[c].jd_ut = cdata->jd_ut;
	period[c].year = cdata->year;
	period[c].mon = cdata->mon;
	period[c].mday = cdata->mday;
	period[c].hour = cdata->hour;
}

void firdaria(struct cdata **cdata, struct pxx **pxx, struct ui *ui, double **planet, int **zodiac)
{
	cp_struct(cdata[CPWHEEL], cdata[ui->cc]);
	double base_degree = pxx[ui->cc]->dsun[LONG];
	int chart_sect = sect(pxx[ui->cc]);
	
	struct tm temp = {0};
	time_t t = 0;

	cpt(cdata[ui->cc], &temp, &t, IN);
	
	const int su = 10, ve = 8, me = 13, mo = 9, sa = 11, ju = 12, ma = 7, no = 3, so = 2;
	
	const int dt[9] = { SE_SUN, SE_VENUS, SE_MERCURY, SE_MOON, SE_SATURN, SE_JUPITER, SE_MARS, SE_TRUE_NODE, SE_MEAN_NODE };
	const int nt[9] = { SE_MOON, SE_SATURN, SE_JUPITER, SE_MARS, SE_TRUE_NODE, SE_MEAN_NODE, SE_SUN, SE_VENUS, SE_MERCURY };
	
	const int dp[9] = { su, ve, me, mo, sa, ju, ma, no, so };
	const int np[9] = { mo, sa, ju, ma, no, so, su, ve, me };
	
	const int *sp = (chart_sect == DAY_SECT) ? dp : np;
	const int *ssp = (chart_sect == DAY_SECT) ? dt : nt;
	
	const char **sym = ui->sym.pl_fname;
	
	int inc = 0, minc = 0;
	
	struct fperiod major[18] = {0};
	struct fperiod minor[18][100] = {0};
	int major_symbol[15];
	int minor_symbol[15][15];
	
	int n = 14;
	int y = 0;
	
	init_pad(ui, LARGE);
	ui_resize(cdata, pxx, ui, planet, zodiac, TRUE);
	
	cp_period(major, cdata[ui->cc], 0);
	for (int i = 0; i < n; ++i)
	{
		major_symbol[i] = ssp[inc];
		cdata[ui->cc]->year += sp[inc];
		calc_return(cdata[ui->cc], base_degree);
		pxx_init(cdata[ui->cc], pxx[ui->cc], ui, planet);
		cp_period(major, cdata[ui->cc], i+1);
		
		struct cdata tmp = *cdata[ui->cc];
		
		cpt(cdata[ui->cc], &temp, &t, OUT);
		*cdata[ui->cc] = tmp;
		
		inc = (inc+1) % 9;
	}
	
	minc = 0;
	
	for (int i = 0; i < n; ++i)
	{
		wattron(ui->pad.pad, COLOR_PAIR (WATER));
		mvwprintw(ui->pad.pad, y++, 2, "%-18s %d.%s.%d",
		sym[major_symbol[i]],
		major[i].year,
		ui->sym.month[major[i].mon],
		major[i].mday);
		wattroff(ui->pad.pad, COLOR_PAIR (WATER));
		mvwprintw(ui->pad.pad, y++, 0, "-------------------------------");
		
		if (sp[i%9] != no && sp[i%9] != so)
		{
			double start = major[i].jd_ut;
			double end = major[i+1].jd_ut;
			double step = (end - start) / 7.0;
			if (step > 0.0)
			{
				minc = i % 9;
				
				for (int j = 0; j < 7; ++j)
				{
					double minor_jd = start + j *step;
					double hour = 0.0;
					
					swe_revjul(minor_jd, cdata[ui->cc]->gflag, &cdata[ui->cc]->year, &cdata[ui->cc]->mon, &cdata[ui->cc]->mday, &hour);
					cpt(cdata[ui->cc], &temp, &t, IN);
					cpt(cdata[ui->cc], &temp, &t, OUT);
					
					cp_period(minor[i], cdata[ui->cc], j);
					
					minor_symbol[i][j] = ssp[minc];
					
					char sub_name[64];
					snprintf(sub_name, sizeof sub_name, "%s/%s",
					sym[major_symbol[i]],
					sym[minor_symbol[i][j]]);
					
					mvwprintw(ui->pad.pad, y++, 5, "%-18s %d.%s.%d",
					sub_name,
					minor[i][j].year,
					ui->sym.month[minor[i][j].mon],
					minor[i][j].mday);
					
					minc = (minc + 1) % 9;
					while (sp[minc] == no || sp[minc] == so)
						minc = (minc + 1) % 9;
				}
			}
		}
		y++;
	}
	
	cp_struct(cdata[ui->cc], cdata[CPWHEEL]);
	int ch = 0;
	pad_refresh(ui);
	doupdate();
	curs_set(1);
	while ((ch = wgetch(ui->pad.pad)) != ERR)
	{
		if (paste(ui->pad.pad, ch))
			continue;
		if (pad_read(ui, ch) == TRUE)
			break;
	}
	curs_set(0);
	ui_resize(cdata, pxx, ui, planet, zodiac, FALSE);
	delwin(ui->pad.pad);
}

void pl_dayhour(WINDOW *win, struct cdata *cdata, int y, int x)
{
	const char *pl[8] = { "sa", "ju", "ma", "su", "ve", "me", "mo", "er" };
	const int weekday_ruler[8] = { 3, 6, 2, 5, 1, 4, 0, 7 };
	
	if (fabs(cdata->last_jd_ut - cdata->jd_ut) > (1 / 1440.0))
	{
		char serr[AS_MAXCH];
		double now = cdata->jd_ut;
		cdata->last_jd_ut = now;
		double geopos[3] = { cdata->dlon, cdata->dlat, 0.0 };
		
		double sunrise, sunset, next_sunrise;
	
		swe_rise_trans(now-1, SE_SUN, NULL, SEFLG_SWIEPH, SE_CALC_RISE, geopos, 0, 0, &sunrise, serr);
		swe_rise_trans(sunrise+0.001, SE_SUN, NULL, SEFLG_SWIEPH, SE_CALC_SET, geopos, 0, 0, &sunset, serr);
		swe_rise_trans(sunset+0.001, SE_SUN, NULL, SEFLG_SWIEPH, SE_CALC_RISE, geopos, 0, 0, &next_sunrise, serr);
		
		double day_hour = (sunset - sunrise) / 12.0;
		double night_hour = (next_sunrise - sunset) / 12.0;
		
		// calculate UTC weekday at midnight
		int sunrise_weekday = (int)(sunrise + 1.5) % 7;
		if (sunrise_weekday > 6 || sunrise_weekday < 0)
			sunrise_weekday = 7;
		cdata->plday_idx = weekday_ruler[sunrise_weekday];
		
		int hour_idx;
		double interval_start, interval_end;
		
		if (now >= sunrise && now < sunset)
		{
			hour_idx = (int)((now - sunrise) / day_hour);
			if (hour_idx > 11) hour_idx = 11;
			
			interval_start = sunrise + hour_idx * day_hour;
			interval_end = interval_start + day_hour;
		}
		else
		{
			int night_idx = (int)((now - sunset) / night_hour);
			if (night_idx < 0) night_idx = 0;
			if (night_idx > 11) night_idx = 11;
			
			hour_idx = 12 + night_idx;
			interval_start = sunset + night_idx * night_hour;
			interval_end = interval_start + night_hour;
		}
		
		cdata->plhour_idx = (cdata->plday_idx + hour_idx) % 7;
		if (cdata->plhour_idx > 6 || cdata->plhour_idx < 0)
			cdata->plhour_idx = 7;
		cdata->plhour_last = (now - interval_start) * 24.0 * 60.0;
		cdata->plhour_next = (interval_end - now) * 24.0 * 60.0;
	}
		
	mvwprintw(win, y, x, ": %s: %s: %02.f: %02.f",
	pl[cdata->plday_idx], pl[cdata->plhour_idx], cdata->plhour_last, cdata->plhour_next);
}
	
void solar_return(struct cdata *cdata, struct pxx *pxx, struct ui *ui)
{
	double base_degree = pxx->dsun[LONG];
	char input[MAXBUF] = {0};
	popup_input(ui, input, "- - solar return - -", "o- - year? - -o");
	if (input[0] != '\0')
	{
		cdata->year = estrtol(input, 1970);
		if (cdata->year > MAX_YEAR || cdata->year < MIN_YEAR)
			cdata->year= 1970;
		calc_return(cdata, base_degree);
	}
}
