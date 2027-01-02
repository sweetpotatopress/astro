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

#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include "astro.h"
#include "ui.h"

void init_pad(struct ui *ui, int size)
{
	ui->pad.pad = newpad(PLINE, PCOL);
	wbkgdset(ui->pad.pad,COLOR_PAIR(M_COLOR));
	keypad(ui->pad.pad, TRUE);
	
	// upper left corner in pad
	ui->pad_y = 0; 
	ui->pad_x = 0;
	
	// where on screen to start drawing
	ui->scr_y = (size == LARGE) ? LARGE_PAD_SCR_Y : SMALL_PAD_SCR_Y;
	ui->scr_x = COLS - PCOL;
	
	// height of displayed region
	ui->scr_h = (size == LARGE) ? LARGE_PAD_SCR_H : SMALL_PAD_SCR_H;
	ui->scr_w = PCOL; // width

	ui->inc = 4;
	ui->tl = 0;
	ui->bl = ui->scr_h;
	
	ui->pad.y = 0;
	ui->pad.x = 0;
}

void pad_refresh(struct ui *ui)
{
	pnoutrefresh(ui->pad.pad, ui->pad_y, ui->pad_x, ui->scr_y, ui->scr_x, ui->scr_y + ui->scr_h, ui->scr_x + ui->scr_w);
}

void up_line(struct ui *ui, int *y)
{
	if (*y > 0)
		(*y)--;
	if (*y <= ui->tl)
		up_pad(ui, y);
}

void down_line(struct ui *ui, int *y)
{
	if (*y < OLINE)
		(*y)++;
	if (*y >= ui->bl)
		down_pad(ui, y);
}

void down_pad(struct ui *ui, int *y)
{
	if (ui->pad_y < OLINE - ui->scr_h - 1)
	{
		ui->pad_y += ui->inc;
		ui->tl += ui->inc;
		ui->bl += ui->inc;
	}
	else
		ui->bl = OLINE;
	if (*y < ui->tl)
		*y = ui->tl;
}

void up_pad(struct ui *ui, int *y)
{
	if (ui->pad_y >= 0) 
	{
		ui->pad_y -= ui->inc;
		ui->tl -= ui->inc;
		ui->bl -= ui->inc;
	}
	if (ui->pad_y < 0)
		ui->pad_y = 0;
	if (ui->tl < 0)
		ui->tl = 0;
	if (ui->bl < ui->scr_h)
		ui->bl = ui->scr_h;
	if (*y >= ui->bl)
		*y = ui->bl-1;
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

void center_pad(struct ui *ui, int *y)
{
	while (*y > ui->bl && ui->bl < OLINE)
		down_pad(ui, y);
	while (*y < ui->tl)
		up_pad(ui, y);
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

static void move_line_seg_down(struct ui *ui, char buf[PLINE][PCOL], int len[PLINE], int *y, int x)
{
	memcpy(buf[*y+1], buf[*y]+x, (size_t)(len[*y]-x));
	add_len(len, *y+1, len[*y]-x);
	minus_len(len, *y, len[*y]-x);
	end_line(buf, *y, len[*y]);
	end_line(buf, *y+1, len[*y+1]);
	
	down_line(ui, y);
}

static void move_word_down(struct ui *ui, char buf[PLINE][PCOL], int len[PLINE], int *y, int *x, int *my)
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
		down_line(ui, y);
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

void pad_clear(struct ui *ui)
{
	memset(ui->pad.buf, 0, sizeof ui->pad.buf);
	memset(ui->pad.buf1, 0, sizeof ui->pad.buf1);
	memset(ui->pad.len, 0, sizeof ui->pad.len);
	ui->pad.my = 0;
	ui->pad.y = 0;
	ui->pad.x = 0;
	werase(ui->pad.pad);
}

void pad_fill(struct ui *ui, char *path)
{
	werase(ui->pad.pad);
	pad_clear(ui);
	char buffer[MAXBUF];
	int line = 0;
	if (access(path, F_OK) == -1)
		return;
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
	
	while (fgets(buffer, sizeof buffer, fp) && line < PLINE)
	{
		size_t n = strlen(buffer);
		memcpy(ui->pad.buf[line], buffer, n);
		ui->pad.buf[line][n] = '\0';
		
		ui->pad.len[line] = (int)n;
		if (n > 0 && ui->pad.buf[line][n-1] == '\n')
			ui->pad.len[line]--;
		if (ui->pad.len[line] > 0)
			ui->pad.my = line;
		line++;
	}
	fclose(fp);
	if (line > 0)
		line--;
	char *p = strrchr(ui->pad.buf[line], '\n');
	if (p)
		*p = '\0';
		
	for (int i = 0; i < PLINE; ++i)
	{
		if (ui->pad.len[i] > 0)
			ui->pad.my = i;
	}
	for (int ty = 0; ty <= ui->pad.my; ty++)
		mvwprintw(ui->pad.pad, ty, 0, "%s", ui->pad.buf[ty]);
}

size_t pad_write(struct ui *ui)
{
	bracketed_paste(FALSE);
	int ts = 4;
		
	wmove(ui->pad.pad, ui->pad.y, ui->pad.x);
	pad_refresh(ui);
	curs_set(1);
	doupdate();
	int ch;
	bool done = FALSE;
	while (!done && (ch = wgetch(ui->pad.pad)) != ERR)
	{
		center_pad(ui, &ui->pad.y);
		if (ui->pad.x < 0)
			ui->pad.x = 0;
		if (ui->pad.x > ui->pad.len[ui->pad.y])
			ui->pad.x = ui->pad.len[ui->pad.y];
		
		if (ch > 31 && ch < 127)
		{
			memmove(
			&ui->pad.buf[ui->pad.y][ui->pad.x+1], 
			&ui->pad.buf[ui->pad.y][ui->pad.x], 
			(size_t)(ui->pad.len[ui->pad.y] - ui->pad.x));
				
			ui->pad.buf[ui->pad.y][ui->pad.x] = (char)ch;
			add_len(ui->pad.len, ui->pad.y, 1);
			add_x(&ui->pad.x, 1);
			
			if (ui->pad.x == CCOL && ch == 32)
			{
				end_line(ui->pad.buf, ui->pad.y, ui->pad.len[ui->pad.y]);
				down_line(ui, &ui->pad.y);
				ui->pad.x = 0;
			}
			else if (ui->pad.len[ui->pad.y] == CCOL)
				move_word_down(ui, ui->pad.buf, ui->pad.len, &ui->pad.y, &ui->pad.x, &ui->pad.my);
		}
		else
		{
			switch(ch)
			{
				case CTRLD:
					down_pad(ui, &ui->pad.y);
				break;
				case CTRLU:
					up_pad(ui, &ui->pad.y);
					break;
				case CTRLA:
					ui->pad.x = 0;
					break;
				case CTRLE:
					ui->pad.x = ui->pad.len[ui->pad.y];
					break;
				case KEY_DOWN:
					end_line(ui->pad.buf, ui->pad.y, ui->pad.len[ui->pad.y]);
					down_line(ui, &ui->pad.y);
					if (ui->pad.x > ui->pad.len[ui->pad.y])
						ui->pad.x = ui->pad.len[ui->pad.y];
					break;
				case KEY_UP:
					if (ui->pad.y > 0 && ui->pad.y == ui->pad.my && ui->pad.len[ui->pad.y] == 0)
						ui->pad.my--;
					end_line(ui->pad.buf, ui->pad.y, ui->pad.len[ui->pad.y]);
					up_line(ui, &ui->pad.y);
					if (ui->pad.x > ui->pad.len[ui->pad.y])
						ui->pad.x = ui->pad.len[ui->pad.y];
					break;
				case KEY_LEFT:
					minus_x(&ui->pad.x);
					break;
				case KEY_RIGHT:
					add_x(&ui->pad.x, 1);
					if (ui->pad.x > ui->pad.len[ui->pad.y])
						ui->pad.x = ui->pad.len[ui->pad.y];
					break;
				case '\n':
					copy_line_down(ui->pad.buf, ui->pad.len, ui->pad.y, &ui->pad.my);
					move_line_seg_down(ui, ui->pad.buf, ui->pad.len, &ui->pad.y, ui->pad.x);
					ui->pad.x = 0;
					break;
				case '\t':
					if (ui->pad.x < 0 || ui->pad.y < 0)
						break;
					if (ui->pad.len[ui->pad.y]+ts <= CCOL)
					{
						memmove(
						&ui->pad.buf[ui->pad.y][ui->pad.x+ts], 
						&ui->pad.buf[ui->pad.y][ui->pad.x], 
						(size_t)(ui->pad.len[ui->pad.y]-ui->pad.x));
						
						for (int i = 0; i < ts; ++i)
							ui->pad.buf[ui->pad.y][ui->pad.x+i] = ' ';
						add_len(ui->pad.len, ui->pad.y, ts);
						add_x(&ui->pad.x, ts);
					}
					break;
				case 127: case 8: case KEY_BACKSPACE:
					if (ui->pad.y == 0 && ui->pad.len[ui->pad.y] == 0 && ui->pad.x == 0)
						break;
					if (ui->pad.y == 0 && ui->pad.x == 0)
						break;
					if (ui->pad.len[ui->pad.y] <= 0)
					{
						copy_line_up(ui->pad.buf, ui->pad.len, ui->pad.y, &ui->pad.my);
						end_line(ui->pad.buf, ui->pad.y, ui->pad.len[ui->pad.y]);
						up_line(ui, &ui->pad.y);
						ui->pad.x = ui->pad.len[ui->pad.y];
						break;
					}
					else if (ui->pad.x == 0 && ui->pad.y > 0)
					{
						bool f = move_line_seg_up(ui->pad.buf, ui->pad.len, ui->pad.y, &ui->pad.x);
						up_line(ui, &ui->pad.y);
						if (f == FALSE)
							ui->pad.x = ui->pad.len[ui->pad.y];
						break;
					}
					if (ui->pad.x > ui->pad.len[ui->pad.y])
						ui->pad.x = ui->pad.len[ui->pad.y];
					minus_x(&ui->pad.x);

					memmove(
					&ui->pad.buf[ui->pad.y][ui->pad.x],
					&ui->pad.buf[ui->pad.y][ui->pad.x+1],
					(size_t)(ui->pad.len[ui->pad.y] - ui->pad.x));
					
					minus_len(ui->pad.len, ui->pad.y, 1);
					break;
				case 27:
					if (esc_case(ui->pad.pad) == TRUE)
						done = TRUE;
					break;
			}
		}
		ui->pad.my = (ui->pad.my < ui->pad.y) ? ui->pad.y : ui->pad.my;
			
		end_line(ui->pad.buf, ui->pad.y, ui->pad.len[ui->pad.y]);
			
		werase(ui->pad.pad);
		for (int ty = 0; ty <= ui->pad.my; ty++)
			mvwprintw(ui->pad.pad, ty, 0, "%s", ui->pad.buf[ty]);
	
		//mvwprintw(ui->pad.pad, 15, 0, "x: %d, y: %d, len[y]: %d my: %d", x, y, ui->pad.len[y], ui->pad.my);
		wmove(ui->pad.pad, ui->pad.y, ui->pad.x);
		pad_refresh(ui);
		doupdate();
	}
	curs_set(0);
	
	size_t n = 0;
	for (int line = 0; line <= ui->pad.my && n < PMAX-1; ++line)
	{
		size_t line_len = strlen(ui->pad.buf[line]);
		memcpy(ui->pad.buf1+n, ui->pad.buf[line], (size_t)line_len);
		n += line_len;
	}
	ui->pad.buf1[n] = '\0';
	
	bracketed_paste(TRUE);
	
	return n;
}

int pad_read(struct ui *ui, int ch)
{
	int *y = &ui->pad.y;
	bool done = FALSE;
	
	switch(ch)
	{
		case CTRLD:
			down_pad(ui, y);
			break;
		case CTRLU:
			up_pad(ui, y);
			break;
		case KEY_DOWN: case 'j':
			down_line(ui, y);
			break;
		case KEY_UP: case 'k':
			up_line(ui, y);
			break;
		case 'q': case 27:
			if (ch == 'q' || esc_case(ui->pad.pad) == TRUE)
				done = TRUE;
			break;
	}

	wmove(ui->pad.pad, *y, 0);
	pad_refresh(ui);
	doupdate();
	return done;
}
