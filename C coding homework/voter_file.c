#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <pthread.h>

#include "ballot.h"
#include "precinct.h"
#include "precinct_map.h"
#include "util.h"


/****** Helpers *****/

// Add any helper functions here.


/***** API function ***/

precinct_map_t *read_voter_file(char *filename) {
  FILE *file = fopen(filename, "r");
  if(!file){
    fprintf(stderr, "file do not exist");
    return NULL;
  }
  precinct_map_t *rv = mk_pm();
  char *line = NULL;
  size_t len = 0;
  ssize_t read;
  while ((read = getline(&line, &len, file)) != -1){
    int trim = trim_trailing_white_space_in_place(line, (int)read);
    if (trim == 0){
      continue;
    }
    char *cursor = line;
    char *precinct_name = strsep(&cursor, ",");
      if(cursor == NULL){
      fprintf(stderr, "only precinct name, no ballot");
      free(line);
      fclose(file);
      free_pm(rv);
      return NULL;
      }
    ballot_t ballot= str_to_ballot(cursor);
    if (ballot == NULL){
      free(line);
      fclose(file);
      free_pm(rv);
      return NULL;
    }
    if (lookup_pm(rv, precinct_name) == NULL){
    precinct_t *precinct = mk_precinct(precinct_name);
    add_precinct_pm(rv, precinct);
    }
    add_ballot_to_precinct(lookup_pm(rv, precinct_name), ballot);
  }
  free(line);
  fclose(file);
  return rv;
}  

