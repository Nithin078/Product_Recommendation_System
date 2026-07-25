#ifndef RECOMMENDER_H
#define RECOMMENDER_H

#include "common.h"
#include "store.h"

typedef struct {
    int product_id;
    double score;
    double graph_score;
    double collab_score;
    double category_score;
} Recommendation;

/* Fill out[] with up to k recommendations for user_id.
 * Returns number of recommendations written (0..k), or STATUS_NOT_FOUND if user missing.
 */
int recommend(Store *store, int user_id, int k, Recommendation *out);

void recommendation_print(const Store *store, const Recommendation *rec, int rank);

#endif /* RECOMMENDER_H */
