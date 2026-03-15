/*
	Single header only library
	code by Nemesis
	13/03/2026
*/
#ifndef TERS_H
#define TERS_H

#if defined(_MSC_VER) || defined(__STDC_NO_VLA__)
#define TERS_HAS_VLA 0
#else
#define TERS_HAS_VLA 1
#endif

#ifndef TERS_DECL 
#define TERS_DECL static inline
#endif 


/*
	tsodings da_append.c implementation
*/
#define da_append(xs, x)                                                             \
    do {                                                                             \
        if ((xs)->count >= (xs)->capacity) {                                         \
            if ((xs)->capacity == 0) (xs)->capacity = 256;                           \
            else (xs)->capacity *= 2;                                                \
            (xs)->items = realloc((xs)->items, (xs)->capacity*sizeof(*(xs)->items)); \
        }                                                                            \
                                                                                     \
        (xs)->items[(xs)->count++] = (x);                                            \
    } while (0)


#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"


#ifdef TERS_TRIM_PREFIX
#define init_view       ters_init_view
#define levestien       ters_levestien
#define lev_similarity  ters_lev_similarity
#define in_str          ters_in_str
#define lev_recommend   ters_lev_recommend
#define list            ters_list
#define list_free       ters_list_free
#define view            ters_view
#define ters_init_view  init_view
#endif

typedef uint8_t   u8;
typedef uint16_t  u16;
typedef uint32_t  u32;
typedef uint64_t  u64;
typedef size_t    usz;

typedef int8_t    i8;
typedef int16_t   i16;
typedef int32_t   i32;
typedef int64_t   i64;

typedef float     f32;
typedef double    f64;
typedef char* str;

typedef struct {
	str data;
	u32 length;
	f64 score;
}ters_view;

typedef struct {
	ters_view* items;
	i32 count;
	i32 capacity;
}ters_list;

typedef struct {
	u32* items;
	i32 count;
	i32 capacity;
}ters_postings;

typedef struct {
	u32 key;
	ters_postings pos;
}ters_tgm;

typedef struct {
	u32 key;
	ters_view value;  // can be replaced by ters_view in here 
}ters_dictionary;

TERS_DECL u32 ters_tgm_pack(char a, char b, char c)
{
	return ((u32)(unsigned char)a << 16) |
		((u32)(unsigned char)b << 8) |
		((u32)(unsigned char)c);
}

TERS_DECL void ters_tgm_unpack(u32 tri, char out[4])
{
	out[0] = (char)((tri >> 16) & 0xFF);
	out[1] = (char)((tri >> 8) & 0xFF);
	out[2] = (char)(tri & 0xFF);
	out[3] = '\0';
}

TERS_DECL void ters_add_postings(ters_postings* post, u32 id);

TERS_DECL ters_tgm* ters_build_tgm_index(ters_dictionary*);

/**
	UTILITY FUNCTIONS FOR TOKENIZING ETC
**/
TERS_DECL ters_view ters_init_view(str, u32, f64);

/*
	Single independent function to calculate the
	levestien distance and returns the distance
	as 32 bit unsigned integer and allocates no memory
	performs operation as a VLA

	Although Flag can be given to change its allocation to
	heap
*/
TERS_DECL u32 ters_levestien(str, str, usz, usz, bool);

/*
	in_heap flag can be passed to change its allocation
*/
TERS_DECL f64 ters_lev_similarity(str, str, usz, usz, bool);

/*
	checks the documents and finds the recommended words that are similar in the document
	documents should be space separated words so that it can parse using the space as a
	separator by default can provide the separator
*/
TERS_DECL ters_list ters_lev_recommend(str, str, str, bool);

/*
	A free function to free the ters_list
*/
TERS_DECL void ters_list_free(ters_list l) {
	free(l.items);
	l.capacity = 0;
	l.count = 0;
}

TERS_DECL ters_dictionary* ters_tmg_load_documents(str, str, usz);

#endif // TERS_H


#ifdef TERS_IMPLEMENTATION
TERS_DECL ters_view ters_init_view(str s1, u32 len, f64 score) {
	return (ters_view) {
		.length = len,
			.data = s1,
			.score = score
	};
}

TERS_DECL u32 ters_levestien(str s1, str s2, usz n, usz m, bool in_heap) {

#if TERS_HAS_VLA
	u32 stack_prev[m + 1];
	u32 stack_curr[m + 1];
#endif
	u32* prev;
	u32* curr;

	if (in_heap || !TERS_HAS_VLA) {
		prev = calloc(m + 1, sizeof(u32));
		curr = calloc(m + 1, sizeof(u32));
	}
	else {
#if TERS_HAS_VLA
		prev = stack_prev;
		curr = stack_curr;
#endif 
	}

	for (u32 j = 0; j <= m; j++) prev[j] = j;

	for (u32 i = 1; i <= n; i++) {
		curr[0] = i;
		for (u32 j = 1; j <= m; j++) {
			if (s1[i - 1] == s2[j - 1])
				curr[j] = prev[j - 1];
			else
				curr[j] = 1 + min(prev[j], min(curr[j - 1], prev[j - 1]));
		}
		u32* temp = prev;
		prev = curr;
		curr = temp;
	}

	u32 res = prev[m];
	if (in_heap || !TERS_HAS_VLA) {
		free(prev);
		free(curr);
	}
	return res;
}

TERS_DECL f64 ters_lev_similarity(str s1, str s2, usz n, usz m, bool in_heap) {
	u32 score = ters_levestien(s1, s2, n, m, in_heap);
	u32 m_ = max(n, m);
	return 1 - ((f64)score / (f64)m_);
}

TERS_DECL bool ters_in_str(char _is, str _in) {
	while (*_in != '\0') {
		if (*_in == _is) return true;
		_in++;
	}
	return false;
}

TERS_DECL ters_list ters_lev_recommend(str documents, str _s, str sep, bool in_heap) {

	/* Experimental */
	if (sep == NULL)
		sep = " ";

	str ptr = documents;
	str start = ptr;

	ters_list l = { 0 };
	usz _sn = strlen(_s);
	f64 thresh = 0.50;

	/* Make ths code under the separate function  */
	while (*ptr != '\0') {
		if (ters_in_str(*ptr, sep)) {
			size_t len = ptr - start;
			if (len > 0) {
				f64 t = ters_lev_similarity(start, _s, len, _sn, in_heap);
				ters_view v = ters_init_view(start, len, t);
				if (t > thresh) {
					da_append(&l, v);
				}
			}
			start = ptr + 1;
		}
		ptr++;
	}

	if (ptr != start) {
		f64 t = ters_lev_similarity(start, _s, ptr - start, _sn, in_heap);
		ters_view v = ters_init_view(start, ptr - start, t);
		if (t > thresh) {
			da_append(&l, v);
		}
	}
	return l;
}

/* TODO: add null options to the separator for better document analysis */
TERS_DECL ters_dictionary* ters_tmg_load_documents(str documents, str sep, usz n) {
	ters_dictionary* dict = NULL;
	str ptr = documents;
	str start = ptr;
	u32 key = 0;

	while (*ptr != '\0' && key < n) {
		if (ters_in_str(*ptr, sep)) {
			usz len = ptr - start;
			if (len > 0) {
				ters_view v = { .data = start, .length = ptr - start };
				hmput(dict, key, v);
				key++;
			}
			start = ptr + 1;
		}
		ptr++;
	}

	if (ptr > start && key < n) {
		ters_view v = { .data = start, .length = ptr - start };
		hmput(dict, key, v);
		key++;
	}
	return dict;
}

TERS_DECL void ters_add_postings(ters_postings* post, u32 id) {
	/* check for duplicacy */
	da_append(post, id);
}

TERS_DECL ters_tgm* ters_build_tgm_index(ters_dictionary* dict) {
	ters_tgm* index = NULL;

	for (usz i = 0; i < hmlen(dict); i++) {
		str v = dict[i].value.data;
		u32 doc_id = dict[i].key;

		for (usz j = 0; j + 2 < dict[i].value.length; j++) {
			u32 chr = ters_tgm_pack(v[j], v[j + 1], v[j + 2]);
			ptrdiff_t idx = hmgeti(index,chr);
			if (idx == -1) {
				ters_tgm t = { 0 };
				t.key = chr;
				hmputs(index, t);
				idx = hmgeti(index, chr);
			}

			ters_add_postings(&index[idx].pos, doc_id);
		}
	}
	return index;
}

#endif // TERS_IMPLEMENTATION