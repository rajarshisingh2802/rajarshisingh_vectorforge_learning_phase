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

class CreateDistanceMetric {
public: 
    static unique_ptr<SimilarityMetric> StringToMetric(string& name) {
        string lower = name;
        //converting name to lower case charecters
        transform(lower.begin(),lower.end(),lower.begin(), [](unsigned char c) { return tolower(c);});

        if(lower == "l2" || lower == "euclidean") {
            return make_unique<EuclideanDist>();
        }
        else if(lower == "cosine") {
            return make_unique<CosineSim>();
        }
        else if(lower == "dot") {
            return make_unique<DotProd>();
        }
        else {
            throw invalid_argument("The given name is not a known similarity metric");
        }
    }
};


class VectorIndex {

private:
    const size_t dimensions_;
    unordered_map<string,vec> vectors_;

    void validatevec(vec& a) const {
        if(a.empty()) {
            throw invalid_argument("Vector cannot be empty");
        }
        if(a.size() != dimensions_) {
            throw invalid_argument("Vector does not have expected dimensions");
        }
    }

public:

    //constructor to initialise a dimension
    VectorIndex(size_t dim);

    //function for showing the dimension of the object
    size_t dimension() const {
        return this->dimensions_;
    }

    //function to show the size of DB i.e. number of stored vectors    
    size_t size() const {
        return this->vectors_.size();
    }

    //function to insert vector along with its id
    void insert(string& id,vec& a) {
        if(id.empty()) {
            throw invalid_argument("Vector id cannot be empty");
        }
        validatevec(a);
        vectors_[id] = a;
    }

    //function to remove a vector
    bool remove(string id) {
        //here since the return type is size_t thus erase returns 1 if element was 
        //found and removed or else return 0 if not found or does not exists
        return vectors_.erase(id) > 0;
    }

    //function to clear the database
    void clear() {
        vectors_.clear();
    }

    //Searchres : a datatype that stores the id of a vector and its distance from the query
    class Searchres {
    public:
        string id;
        double distance;
    };

    //function for searching a vector for a given query and k number
    vector<Searchres> search(vec& query, size_t k, SimilarityMetric& metric) {

        validatevec(query);

        if(k == 0 || vectors_.empty()) {
            return {};
        }

        vector<Searchres> res;
        res.reserve(vectors_.size());

        for(auto& entry : vectors_) {
            auto& id = entry.first;
            auto& v = entry.second;
            double dist = metric.compute(query,v);
            res.push_back({id,dist});
        }

        size_t limit = min(k,res.size());

        auto cmp = [](const Searchres& a, const Searchres& b) {
            if(a.distance != b.distance) {
                return a.distance < b.distance;
            }

            return a.id < b.id;
        };

        partial_sort(res.begin(),res.begin() + limit,res.end(),cmp);
        res.resize(limit);

        return res;
    }



};