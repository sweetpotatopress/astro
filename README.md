<sub>documentation and donations</sub>  
<sub>--o https://sweetpotato.press --o</sub>  
<sub>~:o irc.libera.chat #astro</sub>
--- --- --- --- --- --- ---   
![birth chart drawn in astro](https://sweetpotato.press/img/astro.png)

##### DEPENDENCIES  
ncurses  
iana timezone database  

##### INSTALL
build `make`  
install `doas make install`  

recommended terminal size: 48x145+  
##### KEYBINDS  
```
<S-x> denotes shift+x  
<C-x> denotes ctrl+x  

i			input chart data  
	F1		clear fields  
	tab		fill local time  
	arrows	navigate  
	\		draw chart
	esc		cancel
	
enter		animate chart  
	h/l 	time increment  
	k/j 	up/down  
	0...9	increment count

tab			live update animation
0...9		chart number

w			save chart  
	m		make dir  
	enter	choose dir
	esc		cancel  
	
e		 	load chart  
	l/enter	choose  
	c		write comment  
	d		delete
	esc		cancel  
	
s			solar return
	
t (outer wheel menu)
			transits
			synastry
			fixed stars
			dodekatemoria
			antiscia
			contra-antiscia
			
z (time lord menu)
			zodiacal releasing
			firdaria

f (find menu)
			aspect
			sign ingress
			
h (house system menu)
			whole
			equal
			porphyry
			alcabitus
			campanus
			regiomontanus
			placidus
			morinus
			carter
			polich
			koch
			aries

<S-c>		default config
	tab		fill current chart info
	enter	set default
	space	toggle buttons
	esc		cancel

c			write chart comment
j			write diary
	<C-a>	start of line
	<C-e>	end of line
	esc		save entry
	
<S-j>		read diary
	j/k		down/up line
	h/l		prev/next entry
	<C-d>	scroll down
	<C-u>	scroll up
	
r			redraw chart  
<S-r>		redraw config chart

d			toggle DST
g			toggle gregorian/julian calendar
o 			toggle right table
p			toggle left table
	<S-p>	next page

q			exit astro  
```
##### LICENSE  
astro  
<sub>AGPLv3</sub>
 
swiss ephemeris 3  
<sub>https://github.com/aloistr/swisseph3</sub>
 
geonames - (city-db)  
<sub>CC BY 4.0</sub>
