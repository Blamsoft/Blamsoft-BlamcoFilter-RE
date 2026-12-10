//#define my_fabs(a) (((a) < 0) ? -(a) : (a))
#define fp_type float
#define x b

//#include <stdio.h>

inline void gaussian(fp_type *A, fp_type *b) {
    int columnRowIndices[n];
    for (int k = 0; k < n-1; k++) {
        // Sparsity
        int count = 0;
//        //printf("K: %d\n", k);
//        for (int i = k+1; i < n; i++) {
//            if (A[n*i+k] != 0) {
//                //printf("    I: %d\n", i);
//                columnRowIndices[count] = i;
//                count++;
//            }
//        }
		// Partial pivot
		fp_type cur_max = fabs(A[n*k+k]);
     	int m = k;
        for (int i = k+1; i < n; i++) {
            if (A[n*i+k] != 0) {
                fp_type potential_max = fabs(A[n*i+k]);
                if (potential_max > cur_max) {
                    cur_max = potential_max;
                    m = i;
                }
                columnRowIndices[count] = i;
                count++;
            }
        }
//        for (int sparseIndex = 0; sparseIndex < count; sparseIndex++) {
//            int i = columnRowIndices[sparseIndex];
//            fp_type potential_max = fabs(A[n*i+k]);
//            if (potential_max > cur_max) {
//                cur_max = potential_max;
//                m = i;
//            }
//        }
    	if (m != k) {
            fp_type b_temp = b[k];
            b[k] = b[m];
        	b[m] = b_temp;
            for (int j = k; j < n; j++) {
            	fp_type A_temp = A[n*m+j];
                A[n*m+j] = A[n*k+j];
                A[n*k+j] = A_temp;
            }
      	}
		// Forward elimination
//        for (int i = k+1; i < n; i++) {
//            if (A[n*i+k] != 0) {
//                fp_type factor = A[n*i+k]/A[n*k+k];
//                for (int j = k+1; j < n; j++) {
//                    A[n*i+j] -= factor*A[n*k+j];
//                }
//                b[i] -= factor*b[k];
//            }
//        }
        for (int sparseIndex = 0; sparseIndex < count; sparseIndex++) {
            int i = columnRowIndices[sparseIndex];
            if (A[n*i+k] != 0) { // i == m
                fp_type factor = A[n*i+k]/A[n*k+k];
                for (int j = k+1; j < n; j++) {
                    A[n*i+j] -= factor*A[n*k+j];
                }
                b[i] -= factor*b[k];
            }
        }
    }
	// Back substitution
    for (int i = n-1; i >= 0; i--) {
        //x[i] = b[i];
        for (int j = i+1; j < n; j++) {
            if (A[n*i+j] != 0) {
                x[i] -= A[n*i+j]*x[j];
            }
        }
        if (x[i] != 0) {
            x[i] /= A[n*i+i];
        }
    }
}
