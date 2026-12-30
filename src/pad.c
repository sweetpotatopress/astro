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

#include <string.h>
#include <ctype.h>
#include "astro.h"
#include "ui.h"

void init_pad(struct ui *ui, int y, int scr_h)
{
	ui->pad = newpad(PLINE, PCOL);
	wbkgdset(ui->pad,COLOR_PAIR(M_COLOR));
	keypad(ui->pad, TRUE);
	
	// upper left corner in pad
	ui->pad_y = 0; 
	ui->pad_x = 0;
	
	// where on screen to start drawing
	ui->scr_y = y; 
	ui->scr_x = COLS - PCOL;
	
	// height of displayed region
	ui->scr_h = scr_h;
	ui->scr_w = PCOL; // width

	ui->inc = 4;
	ui->tl = 0;
	ui->bl = ui->scr_h;
}

void pad_refresh(struct ui *ui)
{
	pnoutrefresh(ui->pad, ui->pad_y, ui->pad_x, ui->scr_y, ui->scr_x, ui->scr_y + ui->scr_h, ui->scr_x + ui->scr_w);
}

void up_line(int *y)
{
	if (*y > 0)
		(*y)--;
}

void down_line(int *y)
{
	if (*y < OLINE)
		(*y)++;
}

void down_pad(struct ui *ui)
{
	if (ui->pad_y < OLINE - ui->scr_h - 1)
	{
		ui->pad_y += ui->inc;
		ui->tl += ui->inc;
		ui->bl += ui->inc;
	}
}

void up_pad(struct ui *ui)
{
	if (ui->pad_y >= 0) 
	{
		ui->pad_y -= ui->inc;
		ui->tl -= ui->inc;
		ui->bl -= ui->inc;
	}
	if (ui->pad_y < 0)
		ui->pad_y = 0;
}

static void end_line(char buf[PLINE][PCOL], int y, int len)
{
	buf[y][len] = '\n';
	buf[y][len+1] = '\0';
}

static void minus_len(int len[PLINE], int y, int c)
{
	if ((len[y] - c) >= 0)
		len[y] -= c;
	else
		len[y] = 0;
}

static void add_len(int len[PLINE], int y, int c)
{
	if ((len[y] + c) <= CCOL)
		len[y] += c;
}

static void minus_x(int *x)
{
	if (--*x < 0)
		*x = 0;
}

static void add_x(int *x, int c)
{
	*x += c;
	if (*x > CCOL)
		*x = CCOL;
}

void center_pad(struct ui *ui, int y)
{
	while (y >= ui->bl)
		down_pad(ui);
	while (y <= ui->tl)
		up_pad(ui);
}

static void copy_line_up(char buf[PLINE][PCOL], int len[PLINE], int y, int *my)
{
	for (int i = y; i < *my; ++i)
	{
		memcpy(buf[i], buf[i+1], PCOL);
		len[i] = len[i+1];
	}
	
	memset(buf[*my], 0, PCOL);
	len[*my] = 0;
	--(*my);
}

static void copy_line_down(char buf[PLINE][PCOL], int len[PLINE], int y, int *my)
{
	for (int i = *my; i > y; i--)
	{
		memcpy(buf[i+1], buf[i], PCOL);
		len[i+1] = len[i];
	}
	memset(buf[y+1], 0, PCOL);
	len[y+1] = 0;
	(*my)++;
}

static bool move_line_seg_up(char buf[PLINE][PCOL], int len[PLINE], int y, int *x)
{
	char tmp[PCOL] = {0};
	memcpy(tmp, buf[y], sizeof tmp);
	size_t size = (size_t)len[y];
	
	*x = len[y-1];
	
	if (len[y] + len[y-1] >= CCOL)
	{
		tmp[CCOL - len[y-1]] = '\0';
		char *last = strrchr(tmp, ' ');
		if (!last)
			return FALSE;
		
		size = (size_t)(last - tmp)+1;
	}
	if ((size_t)len[y-1] + size >= CCOL)
		return FALSE;
	if (size < (size_t)len[y])
		memmove(&buf[y][0], &buf[y][size], ((size_t)len[y] - size));
	
	memcpy(buf[y-1]+len[y-1], tmp, size);
	add_len(len, y-1, (int)size);
	minus_len(len, y, (int)size);
	end_line(buf, y-1, len[y-1]);
	end_line(buf, y, len[y]);
	
	return TRUE;
}

static void move_line_seg_down(char buf[PLINE][PCOL], int len[PLINE], int *y, int x)
{
	memcpy(buf[*y+1], buf[*y]+x, (size_t)(len[*y]-x));
	add_len(len, *y+1, len[*y]-x);
	minus_len(len, *y, len[*y]-x);
	end_line(buf, *y, len[*y]);
	end_line(buf, *y+1, len[*y+1]);
	
	down_line(y);
}

static void move_word_down(char buf[PLINE][PCOL], int len[PLINE], int *y, int *x, int *my)
{
	if (*y < 0 || *y + 1 >= PLINE)
		return;
		
	int word_start = len[*y];
	
	while (word_start > 0 && !isblank((unsigned char)buf[*y][word_start-1]))
		--word_start;
		
	int word_len = len[*y] - word_start;
	if (word_len >= CCOL-1)
		return;
		
	int shift = word_len + (isblank((unsigned char)buf[*y+1][0]) ? 0 : 1);
	
	if (len[*y+1] + shift > CCOL)
		copy_line_down(buf, len, *y, my);
		
	// shift dst right by shift elements.
	memmove(&buf[*y+1][shift], &buf[*y+1][0], (size_t)(len[*y+1]));
	
	if (shift > word_len)
		buf[*y+1][word_len] = ' ';
	
	// copy word to dst
	memcpy(buf[*y+1], &buf[*y][word_start], (size_t)word_len);
	minus_len(len, *y, word_len);
	
	if (*y+1 > *my)
		(*my)++;
	
	if (*x == CCOL || *x >= word_start)
	{
		end_line(buf, *y, len[*y]);
		down_line(y);
		add_len(len, *y, shift);
		if (*x >= word_start)
			*x = (*x - word_start);
		else
			*x = word_len;
	}
	else
	{
		add_len(len, *y+1, shift);
		end_line(buf, *y+1, len[*y+1]);
	}
}

void pad_fill(struct ui *ui, struct pad *pad, char *path)
{
	werase(ui->pad);
	memset(pad->buf, 0, sizeof pad->buf);
	memset(pad->buf1, 0, sizeof pad->buf1);
	char buffer[MAXBUF];
	int line = 0;
	FILE *fp = fopen(path, "r");
	if (!fp)
		return;
		
	while (fgets(buffer, sizeof buffer, fp))
	{
		if (line == 1)
			break;
		line++;
	}
	line = 0;
	
	while (fgets(buffer, sizeof buffer, fp))
	{
		pad->len[line] = (int)strlen(buffer);
		if (pad->len[line] > 0)
			pad->my = line;
		pad->buf[line][pad->len[line]] = '\0';
		memcpy(pad->buf[line], buffer, (size_t)pad->len[line]+1);
		line++;
	}
	fclose(fp);
	if (line > 0)
		line--;
	char *p = strrchr(pad->buf[line], '\n');
	if (p)
		*p = '\0';
		
	for (int i = 0; i < PLINE; ++i)
	{
		pad->len[i] = (int)strlen(pad->buf[i]);
		if (pad->len[i] > 0)
			pad->my = i;
	}
	for (int ty = 0; ty <= pad->my; ty++)
		mvwprintw(ui->pad, ty, 0, "%s", pad->buf[ty]);
}

size_t pad_write(struct ui *ui, struct pad *pad)
{
	int y = pad->my;
	int x = pad->len[pad->my];
	
	int ts = 4;
	
	wmove(ui->pad, y, x);
	pad_refresh(ui);
	curs_set(1);
	doupdate();
	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad)) != ERR)
	{
		center_pad(ui, y);
		if (x < 0)
			x = 0;
		if (x > pad->len[y])
			x = pad->len[y];
		
		if (ch > 31 && ch < 127)
		{
			memmove(&pad->buf[y][x+1], &pad->buf[y][x], (size_t)(pad->len[y] - x));
				
			pad->buf[y][x] = (char)ch;
			add_len(pad->len, y, 1);
			add_x(&x, 1);
			
			if (x == CCOL && ch == 32)
			{
				end_line(pad->buf, y, pad->len[y]);
				down_line(&y);
				x = 0;
			}
			else if (pad->len[y] == CCOL)
				move_word_down(pad->buf, pad->len, &y, &x, &pad->my);
		}
		else
		{
			switch(ch)
			{
				case CTRLE:
					down_pad(ui);
					break;
				case CTRLY:
					up_pad(ui);
					break;
				case KEY_DOWN:
					end_line(pad->buf, y, pad->len[y]);
					down_line(&y);
					if (x > pad->len[y])
						x = pad->len[y];
					break;
				case KEY_UP:
					if (y > 0 && y == pad->my && pad->len[y] == 0)
						pad->my--;
					end_line(pad->buf, y, pad->len[y]);
					up_line(&y);
					if (x > pad->len[y])
						x = pad->len[y];
					break;
				case KEY_LEFT:
					minus_x(&x);
					break;
				case KEY_RIGHT:
					add_x(&x, 1);
					if (x > pad->len[y])
						x = pad->len[y];
					break;
				case '\n':
					copy_line_down(pad->buf, pad->len, y, &pad->my);
					move_line_seg_down(pad->buf, pad->len, &y, x);
					x = 0;
					break;
				case '\t':
					if (x < 0 || y < 0)
						break;
					if (pad->len[y]+ts <= CCOL)
					{
						memmove(&pad->buf[y][x+ts], &pad->buf[y][x], (size_t)(pad->len[y]-x));
						for (int i = 0; i < ts; ++i)
							pad->buf[y][x+i] = ' ';
						add_len(pad->len, y, ts);
						add_x(&x, ts);
					}
					break;
				case 127: case 8: case KEY_BACKSPACE:
					if (y == 0 && pad->len[y] == 0 && x == 0)
						break;
					if (y == 0 && x == 0)
						break;
					if (pad->len[y] <= 0)
					{
						copy_line_up(pad->buf, pad->len, y, &pad->my);
						end_line(pad->buf, y, pad->len[y]);
						up_line(&y);
						x = pad->len[y];
						break;
					}
					else if (x == 0 && y > 0)
					{
						bool f = move_line_seg_up(pad->buf, pad->len, y, &x);
						up_line(&y);
						if (f == FALSE)
							x = pad->len[y];
						break;
					}
					if (x > pad->len[y])
						x = pad->len[y];
					minus_x(&x);

					memmove(&pad->buf[y][x], &pad->buf[y][x+1], (size_t)(pad->len[y] - x));
					minus_len(pad->len, y, 1);
					break;
				case 27:
					if (esc_case(ui->pad) == TRUE)
						done = TRUE;
					break;
			}
		}
		pad->my = (pad->my < y) ? y : pad->my;
			
		end_line(pad->buf, y, pad->len[y]);
			
		werase(ui->pad);
		for (int ty = 0; ty <= pad->my; ty++)
			mvwprintw(ui->pad, ty, 0, "%s", pad->buf[ty]);
	
		//mvwprintw(ui->pad, 15, 0, "x: %d, y: %d, len[y]: %d my: %d", x, y, pad->len[y], pad->my);
		wmove(ui->pad, y, x);
		pad_refresh(ui);
		doupdate();
	}
	curs_set(0);
	
	size_t n = 0;
	for (int line = 0; line <= pad->my && n < PMAX-1; ++line)
	{
		size_t line_len = strlen(pad->buf[line]);
		memcpy(pad->buf1+n, pad->buf[line], (size_t)line_len);
		n += line_len;
	}
	pad->buf1[n] = '\0';
	
	return n;
}

void pad_read(struct ui *ui)
{
	int y = 0;
	
	wmove(ui->pad, y, 0);
	
	pad_refresh(ui);
	curs_set(1);

	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad)) != ERR)
	{
		if (y >= ui->bl)
			down_pad(ui);
		else if (y <= ui->tl)
			up_pad(ui);
	
		switch(ch)
		{
			case CTRLE:
				down_pad(ui);
				y+= ui->inc;
				break;
			case CTRLY:
				up_pad(ui);
				y-= ui->inc;
				break;
			case KEY_DOWN: case 'j':
				down_line(&y);
				break;
			case KEY_UP: case 'k':
				up_line(&y);
				break;
			case '\n':
				down_line(&y);
				break;
			case 'q': case 27:
				if (ch == 'q' || esc_case(ui->pad) == TRUE)
					done = TRUE;
				break;
		}
		curs_set(1);
	
		wmove(ui->pad, y, 0);
		pad_refresh(ui);
		doupdate();
	}
	curs_set(0);
}
