#include<iostream>
#include<bits/stdc++.h>
using namespace std;

using vec = vector<double>;

class SimilarityMetric {

public:
    virtual ~SimilarityMetric() = default;
    virtual double compute(vec& a,vec& b) const = 0;
};

class EuclideanDist : public SimilarityMetric {

public:
    double compute(vec& a , vec& b) const {
        if(a.empty() || a.size() != b.size()) {
            throw invalid_argument("Vectors must be non-empty and of equal dimension");
        }

        double sum = 0.0;
        for(int i = 0;i < a.size();i++) {
            double diff = a[i] - b[i];
            sum += diff * diff;
        }

        return sqrt(sum);
    }
};

class CosineSim : public SimilarityMetric {

public:
    double compute(vec& a,vec& b) const {
        if(a.empty() || a.size() != b.size()) {
            throw invalid_argument("Vectors must be non-empty and of equal dimension");
        }

        double sum_sq_a = 0.0, sum_sq_b = 0.0, dotprod = 0.0;
        for(int i = 0;i < a.size();i++) {
            sum_sq_a += a[i] * a[i];
            sum_sq_b += b[i] * b[i];
            dotprod += a[i] * b[i];
        }

        double cosine_val = dotprod /(sqrt(sum_sq_a) * sqrt(sum_sq_b));
        return cosine_val;
    }
};

class DotProd : public SimilarityMetric {

public:
    double compute(vec& a, vec& b) const {
        if(a.empty() || a.size() != b.size()) {
              throw invalid_argument("Vectors must be non-empty and of equal dimension");
        }

        double dotprod = 0.0;
        for(int i = 0;i < a.size();i++) {
            dotprod += a[i] * b[i];
        }

        return -dotprod;
    }
};

