#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define min(a,b) ((a) < (b) ? (a) : (b))
#define DECAY_RATE 0.1 		/* scales interval growth downwards with reps */
#define MIN_INTERVAL 8*60*60 	/* eight hours */

int
main(void)
{
	char buf[BUFSIZ], line[64];
	int  duect = 0, passct = 0;

	/* use controlling terminal (/dev/tty) for user interaction:
	 * - stdin is already busy feeding smallrote the studylist
	 * - stdout is already busy outputting smallrote's prints */
	FILE *tty_in  = fopen("/dev/tty", "r");
	FILE *tty_out = fopen("/dev/tty", "w");

	while (fgets(buf, sizeof buf, stdin)) {
		/* get fresh timestamp to avoid 
		 * batching cards at identical due times */
		int  now = (int)time(NULL);
		char save[BUFSIZ];
		strncpy(save, buf, sizeof save);

		/* parse */
		char *p = buf;
		char *due_str      = strsep(&p, "|");
		char *front        = strsep(&p, "|");
		char *back         = strsep(&p, "|");
		char *created      = strsep(&p, "|");
		char *reps_str     = strsep(&p, "|");
		char *interval_str = strsep(&p, "|");

		if (!(due_str && front && back && created && reps_str &&
		      interval_str)) {
			fprintf(tty_out, "skipping: %s", save);
			fputs(save, stdout);
			continue;
		}

		/* check if due */
		int due = atoi(due_str);
		if (due > now) {  
			fputs(save, stdout);
			continue;
		}
		duect++;

		int reps     = atoi(reps_str);
		int interval = atoi(interval_str);

		/* quizz */
		fprintf(tty_out, "[%d] %s", duect, front);
		fflush(tty_out);

		/* wait for Enter; exit on ctrl+d */
		if (!fgets(line, sizeof line, tty_in))
			break;

		fprintf(tty_out, "\r%s", back);
		fflush(tty_out);

		if (!fgets(line, sizeof line, tty_in))
			break;
		int ch = line[0]; 

		/* accept space, p, P, or no char (immediate Enter) as pass */
		/* custom SM2-like algorithm
		 * pass: 
		 *	multiplier = max(2 - reps*0.1, 1.2), reps += 1;
		 * fail:
		 *	multiplier = 0.2, reps = 0 */
		int pass = (ch == ' ' || ch == 'p' || ch == 'P' || ch == '\n');
		if (pass) {
			fprintf(tty_out, "\rPASS\n\n");
			passct++;
			reps++;
			float multiplier = 2 - reps * DECAY_RATE;
			if (multiplier < 1.2)
				multiplier = 1.2;
			interval = (int)(interval * multiplier);
		} else {
			fprintf(tty_out, "\rFAIL\n\n");
			reps = 0;
			interval = min(interval/5, MIN_INTERVAL);
		}

		printf("%d|%s|%s|%s|%d|%d\n",
		       now + interval, front, back, created, reps, interval);
	}

	fprintf(tty_out, "[%d/%d] %s %s", passct, duect, 
			 duect != 1 ? "reviews" : "review", "passed\n");

	return 0;
}
