a.out: s2html_main.c s2html_conv.c s2html_event.c
	gcc s2html_main.c s2html_conv.c s2html_event.c -o a.out

clean:
	rm -f a.out
