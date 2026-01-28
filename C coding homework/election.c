/*
 * CMSC 14300
 * Autumn 2025
 * Homework #8: Election implementation
 *
 * You will modify this file
 */


#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "election.h"

#include "candidates.h"
#include "precinct.h"
#include "precinct_map.h"
#include "record_election_results.h"
#include "voter_file.h"
#include "util.h"


/********** Helpers **********/

// YOUR HELPER FUNCTIONS GO HERE...

/*
 *This Version doesn't use threads and is not used below
 *count_votes: count the total votes from a precinct_map not using threads.
 *
 *pm: precinct_map of interest
 *viable_candi: viable candidates
 *num_available_votes: an out parameter for returning num of available votes
 *num_exhausted_votes: an out parameter for returning num of exhausted votes
 *
 * Return: a list of unsigned int of votes got by each viable candidates
 */
unsigned int *count_votes(precinct_map_t *pm, 
                          candidates_t *viable_candi, 
                          unsigned int *num_available_votes, 
                          unsigned int *num_exhausted_votes){
  unsigned int num_can = viable_candi->num_candidates;
  *num_available_votes = 0;
  *num_exhausted_votes = 0;
  unsigned int *count = (unsigned int *)calloc(num_can, sizeof(unsigned int));
  if (count == NULL){
    fprintf(stderr, "run out of space at count_votes\n");
    exit(1);
  }

  unsigned int num_precincts = get_num_entries_pm(pm);
  char **pre_names = (char **)malloc(sizeof(char *) * num_precincts);
  if (pre_names == NULL){
    fprintf(stderr, "run out of space at count_vots\n");
    free(count);
    exit(1);
  }
  get_names_pm(pm, pre_names, (int)num_precincts);

  for (int i = 0; i < num_precincts; i++){
    precinct_t *precinct = lookup_pm(pm, pre_names[i]);
    unsigned int pre_num_exhausted = 0;
    unsigned int *pre_count = 
      count_votes_precinct(precinct, viable_candi, &pre_num_exhausted);
    *num_exhausted_votes = *num_exhausted_votes + pre_num_exhausted;
    for (int j = 0; j < num_can; j++){
      count[j] = count[j] + pre_count[j];
    }
  }

  for (int j = 0; j < num_can; j++){
    *num_available_votes = *num_available_votes + count[j];
  }
  free(pre_names);
  return count;
}

/*
 *structure used to pass arguments to the worker 
 *and for the worker to send results back
 *precinct: input precinct 
 *viable_candi: input viable candidates
 *num_exhausted_votes: output exhausted ballots number\
 *pre_count: output count
 */
typedef struct worker{
  precinct_t *precinct;
  candidates_t *viable_candi;
  unsigned int num_exhausted_votes;
  unsigned int *pre_count;
} worker_t;


/*worker: return the num_exhausted_votes and pre_count to the structure*/
void *worker(void *data){
  worker_t *args = data;
  precinct_t *precinct = args->precinct;
  candidates_t *viable_candi = args->viable_candi;
  unsigned int num_exhausted_votes = 0;
  unsigned int *pre_count = 
    count_votes_precinct(precinct, viable_candi, &num_exhausted_votes);
    args->num_exhausted_votes =num_exhausted_votes;
    args->pre_count = pre_count;
  return NULL;
}

/*
 *This Version uses threads
 *count_votes: count the total votes from a precinct_map not using threads.
 *
 *pm: precinct_map of interest
 *viable_candi: viable candidates
 *num_available_votes: an out parameter for returning num of available votes
 *num_exhausted_votes: an out parameter for returning num of exhausted votes
 *
 * Return: a list of unsigned int of votes got by each viable candidates
 */
unsigned int *t_count_votes(precinct_map_t *pm,
                          candidates_t *viable_candi,
                          unsigned int *num_available_votes,
                          unsigned int *num_exhausted_votes){
  unsigned int num_can = viable_candi->num_candidates;
  *num_available_votes = 0;
  *num_exhausted_votes = 0;
  unsigned int *count = (unsigned int *)calloc(num_can, sizeof(unsigned int));
  if (count == NULL){
    fprintf(stderr, "run out of space at count_votes\n");
    exit(1);
  }

  unsigned int num_precincts = get_num_entries_pm(pm);
  char **pre_names = (char **)malloc(sizeof(char *) * num_precincts);
  if (pre_names == NULL){
    fprintf(stderr, "run out of space at count_votes\n");
    free(count);
    exit(1);
  }
  get_names_pm(pm, pre_names, (int)num_precincts);

  pthread_t *tids = (pthread_t *)malloc(sizeof(pthread_t) * num_precincts);
  if (tids == NULL){
    fprintf(stderr, "run out of space at count_votes\n");
    free(count);
    free(pre_names);
    exit(1);
  }
  worker_t *worker_args = (worker_t *)malloc(sizeof(worker_t) * num_precincts);
  if (worker_args == NULL){
    fprintf(stderr, "run out of space at count_votes\n");
    free(count);
    free(pre_names);
    free(tids);
    exit(1);
  }

  for (int i = 0; i < num_precincts; i++){
    worker_args[i] = (worker_t){
      .precinct = lookup_pm(pm, pre_names[i]),
      .viable_candi = viable_candi,
      .pre_count = NULL,
      .num_exhausted_votes = 0
    };
    pthread_create(&tids[i], 0, worker, &worker_args[i]);
  }

  for (int i = 0; i < num_precincts; i++){
    pthread_join(tids[i], 0);
    for (int j = 0; j < num_can; j++){
      count[j] = count[j] + worker_args[i].pre_count[j];
    }
    free(worker_args[i].pre_count);
    *num_exhausted_votes = 
      *num_exhausted_votes + worker_args[i].num_exhausted_votes;
  }

  for (int j = 0; j < num_can; j++){
    *num_available_votes = *num_available_votes + count[j];
  }
  free(tids);
  free(pre_names);
  free(worker_args);
  return count;
}





/*
 *find_winner: if one of the candidates get more than half of the available 
 *  votes, return the winning index, or return -1
 *
 *count: count of each candidates' votes
 *num_available_votes: num of available votes
 *num_can: number of candidates, equivalent to the length of teh count
 *
 * Return: index of the winner or -1
 */
int find_winner(unsigned int *count, 
                unsigned int num_available_votes, 
                unsigned int num_can){
  for (int i = 0; i < num_can; i++){
    if (2 * count[i] > num_available_votes){
      return i;
    }
  }
  return -1;
}


/*
 *find_drop_index: find the index of lowest count candidate to be dropped
 *
 *count: count of each candidates' votes
 *num_can: number of candidates, equivalent to the length of teh count
 *
 * Return: index of the one to be dropped
 */
int find_drop_index(unsigned int *count, unsigned int num_can){
  unsigned int min = count[0];
  int min_idx = 0;
  for (int i = 0; i < num_can; i++){
    if (count[i] <= min){
      min = count[i];
      min_idx = i;
    }
  }
  return min_idx;
}



/********** API function **********/

/* run_election: see election.h file for the header comment */
election_results_t *run_election(char *voter_filename, char *candidate_filename) {
  candidates_t *viable_candi = read_candidates_from_file(candidate_filename);
  if (viable_candi == NULL){
    fprintf(stderr, "read file candidate problem\n");
    return NULL;
  }

  precinct_map_t *pm = read_voter_file(voter_filename);
  if (pm == NULL){
    fprintf(stderr, "read file precinct_map problem\n");
    free_candidates(viable_candi);
    return NULL;
  }

  election_results_t *rv = mk_election_results();
  unsigned int round_num = 1;
  for (;;){
    unsigned int num_available_votes = 0;
    unsigned int num_exhausted_votes = 0;
    unsigned int *count = t_count_votes(pm, 
                                      viable_candi, 
                                      &num_available_votes, 
                                      &num_exhausted_votes);
    int winner_idx = find_winner(count, 
                                 num_available_votes, 
                                 viable_candi->num_candidates);
    int drop_idx = -1;
    if (winner_idx >= 0){
      round_results_t *round_result = mk_round_result(round_num,
                                                      winner_idx,
                                                      drop_idx,
                                                      num_available_votes,
                                                      num_exhausted_votes,
                                                      viable_candi,
                                                      count);
      add_result(rv, round_result);
      break;
    } else {
      drop_idx = find_drop_index(count, viable_candi->num_candidates);
      round_results_t *round_result = mk_round_result(round_num,
                                                      winner_idx,
                                                      drop_idx,
                                                      num_available_votes,
                                                      num_exhausted_votes,
                                                      viable_candi,
                                                      count);
      add_result(rv, round_result);
      viable_candi = drop_candidate_by_idx(viable_candi, drop_idx);
      round_num = round_num + 1;
    }
  }
  free_pm(pm);
  return rv;
}

