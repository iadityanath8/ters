#define TERS_TRIM_PREFIX
#define TERS_IMPLEMENTATION
#include "ters.h"





i32 main() {
	str k = "Har haal ma boyfriend boyfriend girlfrint waali chui hondi ni pahad ma byu kar kaki tu chod delop haath bich baato maa villain waala hath delo tere gaal ma";
	ters_dictionary* d = ters_tmg_load_documents(k, " ", strlen(k));
	ters_tgm* t = ters_build_tgm_index(d);

	//ters_view v = hmget(d, t[1].pos.items[1]);
	//printf("%.*s\n", v.length,v.data);

	for (usz i = 0; i < hmlen(t); i++) {
		char out[4];
		ters_tgm_unpack(t[i].key, out);
		printf("%s", out);
		for (usz j = 0; j < t[i].pos.count; j++) {
			printf(" - %d -",  t[i].pos.items[j]);
		}
		printf("\n");
	}

	hmfree(d);
	hmfree(t);
	return 0;
}

i32 main3() {
	list l = lev_recommend("This is me in here there lauda kaam dhaam naam jaan", "aam", NULL, false);

	for (usz i = 0; i < l.count; i++) {
		printf("%.*s %f\n", l.items[i].length, l.items[i].data, l.items[i].score);
	}

	return 0;
}