#pragma once

#include <iterator>
#include <type_traits>
#include <vector>
#include <utility>
#include <string>
#include <sstream>
#include <functional>
#include <optional>
#include <queue>
#include <filesystem>
#include <system_error>
#include <fstream>
#include <expected>
#include <unordered_map>

template <typename Container>
class DataFlow {
public:
    using ContainerType = std::conditional_t<std::is_lvalue_reference_v<Container>, Container, std::decay_t<Container>>;
    using Iterator   = decltype(std::begin(std::declval<ContainerType&>()));
    using ValueType  = typename std::iterator_traits<Iterator>::value_type;
    using value_type = ValueType;

    explicit DataFlow(Container&& cont)
      : containerData(std::forward<Container>(cont)) {}

    Iterator begin()       { return std::begin(containerData); }
    Iterator end()         { return std::end(containerData); }
    Iterator begin() const { return std::begin(containerData); }
    Iterator end()   const { return std::end(containerData); }

private:
    ContainerType containerData;
};

template <typename LHS, typename RHS, typename = std::enable_if_t<std::is_invocable_v<std::decay_t<RHS>, LHS&&>>>
auto operator|(LHS&& lhs, RHS&& rhs) {
    return std::forward<RHS>(rhs)(std::forward<LHS>(lhs));
}

template <typename L1, typename L2, typename RHS,
          typename = std::enable_if_t<
            std::is_invocable_v<std::decay_t<RHS>, L1&&> &&
            std::is_invocable_v<std::decay_t<RHS>, L2&&>
          >>
auto operator|(std::pair<L1,L2>&& lhs, RHS&& rhs) {
    return std::make_pair(
        std::forward<L1>(lhs.first)  | std::forward<RHS>(rhs),
        std::forward<L2>(lhs.second) | std::forward<RHS>(rhs)
    );
}


template <typename L1, typename L2, typename RHS,
          typename = std::enable_if_t<
            std::is_invocable_v<std::decay_t<RHS>, const L1&&> &&
            std::is_invocable_v<std::decay_t<RHS>, const L2&&>
          >>
auto operator|(const std::pair<L1,L2>&& lhs, RHS&& rhs) {
    return std::make_pair(
        std::forward<L1>(lhs.first)  | std::forward<RHS>(rhs),
        std::forward<L2>(lhs.second) | std::forward<RHS>(rhs)
    );
}

template <typename Container>
auto AsDataFlow(Container&& c) {
    return DataFlow<Container>(std::forward<Container>(c));
}

class AsVectorOp {
public:
    template <typename Flow>
    auto operator()(Flow&& f) const {
        using E = std::decay_t<decltype(*std::begin(f))>;
        std::vector<E> v;
        for (auto&& x : f) 
            v.push_back(std::forward<decltype(x)>(x));
        return v;
    }
};

inline AsVectorOp AsVector(){ 
    return {}; 
}   

template <typename Pred>
class FilterOp {
    Pred pred_;
public:
    explicit FilterOp(Pred p) : pred_(std::move(p)) {}
    template <typename Flow>
    class FilteredFlow {
        Flow flow_;
        Pred const& pred_;
        using It = decltype(std::begin(std::declval<Flow&>()));
    public:
        using value_type = std::decay_t<decltype(*std::declval<It>())>;
        class Iterator {
            It it_, end_;
            Pred const* p_;
            void skip() { 
                while (it_ != end_ && !(*p_)(*it_)) 
                    ++it_; 
            }
        public:
            using iterator_category = std::input_iterator_tag;
            using value_type        = std::decay_t<decltype(*std::declval<It>())>;
            using difference_type   = std::ptrdiff_t;
            using pointer           = value_type*;
            using reference         = value_type&;

            Iterator(It b, It e, Pred const* pp) : it_(b), end_(e), p_(pp) { 
                skip(); 
            }
            value_type operator*() const { 
                return *it_; 
            }
            Iterator& operator++() { 
                ++it_; 
                skip(); 
                return *this; 
            }
            bool operator!=(const Iterator& o) const { 
                return it_ != o.it_; 
            }
        };        
        
        template <typename F>
        FilteredFlow(F&& f, Pred const& pr) : flow_(std::forward<F>(f)), pred_(pr) {}

        Iterator begin() { 
            return { std::begin(flow_), std::end(flow_), &pred_ }; 
        }

        Iterator end() { 
            return { std::end(flow_), std::end(flow_), &pred_ }; 
        }
    };

    template <typename FlowIn>
    auto operator()(FlowIn&& f) const {
        using Base = std::decay_t<FlowIn>;
        return FilteredFlow<Base>(std::forward<FlowIn>(f), pred_);
    }
};

template <typename P> 
auto Filter(P&& p){
    return FilterOp<std::decay_t<P>>(std::forward<P>(p));
}

class DropNulloptOp {
public:
    template <typename Flow>
    class DropNullFlow {
        Flow flow_;
        using Opt = typename std::decay_t<Flow>::value_type;
        using T = typename Opt::value_type;
        using It = decltype(std::begin(std::declval<Flow&>()));
    public:
        class Iterator {
            It it_, end_;
            void skip() {
                while (it_!=end_ && !it_->has_value()) 
                    ++it_;
            }
        public:
            Iterator(It b, It e): it_(b), end_(e){ 
                skip(); 
            }
            T operator*() const { 
                return **it_; 
            }
            Iterator& operator++(){ 
                ++it_; 
                skip(); 
                return *this; 
            }
            bool operator!=(Iterator const& o) const{ 
                return it_!=o.it_; 
            }
        };

        DropNullFlow(Flow&& f) : flow_(std::forward<Flow>(f)) {}

        Iterator begin() { 
            return { std::begin(flow_), std::end(flow_) }; 
        }
        Iterator end() { 
            return { std::end(flow_), std::end(flow_) }; 
        }
    };

    template <typename Flow>
    auto operator()(Flow&& f) const {
        return DropNullFlow<Flow>(std::forward<Flow>(f));
    }
};
inline DropNulloptOp DropNullopt(){ 
    return {}; 
}

template <typename F>
class TransformOp {
    F func_;
public:
    explicit TransformOp(F f): func_(std::move(f)) {}
    template <typename Flow>
    class Transformed {
        Flow flow_;
        F const& f_;
        using It = decltype(std::begin(std::declval<Flow&>()));
        using R  = std::invoke_result_t<F, decltype(*std::declval<It>())>;
    public:
        class Iterator {
            It it_;
            F const* fp_;
        public:
            Iterator(It b, F const* p): it_(b), fp_(p) {}
            R operator*() const { 
                return (*fp_)(*it_); 
            }
            Iterator& operator++(){ 
                ++it_; 
                return *this; 
            }
            bool operator!=(Iterator const& o) const{ 
                return it_!=o.it_; 
            }
        };

        Transformed(Flow&& f, F const& fn) : flow_(std::forward<Flow>(f)), f_(fn) {}

        Iterator begin() { 
            return { std::begin(flow_), &f_ }; 
        }
        Iterator end() { 
            return { std::end(flow_), &f_ }; 
        }
    };

    template <typename Flow>
    auto operator()(Flow&& f) const {
        return Transformed<Flow>(std::forward<Flow>(f), func_);
    }
};
template <typename F> 
auto Transform(F&& f){
    return TransformOp<std::decay_t<F>>(std::forward<F>(f));
}

template <typename Delim>
class WriteOp {
    std::ostream& os_;
    Delim delim_;
public:
    WriteOp(std::ostream& o, Delim d) : os_(o), delim_(std::move(d)) {}
    template <typename Flow>
    Flow operator()(Flow&& f) const {
        for (auto&& x : f) 
            os_<<x<<delim_;
        return std::forward<Flow>(f);
    }
};

template <typename D> 
auto Write(std::ostream& os, D&& d){
    return WriteOp<std::decay_t<D>>(os, std::forward<D>(d));
}

class OutOp {
    std::ostream& os_;
    std::string delim_;
public:
    OutOp(std::ostream& o, std::string d="\n") : os_(o), delim_(std::move(d)) {}

    template <typename Flow>
    Flow operator()(Flow&& f) const {
        bool first=true;
        for (auto&& x : f){
            if(!first) 
                os_<<delim_;
            first=false; 
            os_<<x;
        }
        if(!first) 
            os_<<delim_;
        return std::forward<Flow>(f);
    }
};
inline OutOp Out(std::ostream& os, std::string d="\n"){
    return OutOp(os, std::move(d));
}

class SplitOp {
    std::string delims_;
public:
    explicit SplitOp(std::string d) : delims_(std::move(d)) {}

    template <typename Flow>
    class SplitFlow {
        Flow flow_;
        std::string delims_;
        using It = decltype(std::begin(std::declval<Flow&>()));
    public:
        class Iterator {
            It it_, end_;
            char delim_;
            std::string token_;
            void nextToken() {
                token_.clear();
                while(it_!=end_) {
                    auto& s = *it_;
                    if(std::getline(s, token_, delim_)) 
                        return;
                    ++it_;
                }
            }
        public:
            Iterator(It b, It e, char d) : it_(b), end_(e), delim_(d) { nextToken(); }
            std::string const& operator*() const{ 
                return token_; 
            }
            Iterator& operator++(){ 
                nextToken(); 
                return *this; 
            }
            bool operator!=(Iterator const& o) const{ 
                return it_!=o.it_; 
            }
        };

        SplitFlow(Flow&& f, std::string d) : flow_(std::forward<Flow>(f)), delims_(std::move(d)) {}

        Iterator begin() { 
            return { std::begin(flow_), std::end(flow_), delims_.front() }; 
        }
        Iterator end() { 
            return { std::end(flow_),   std::end(flow_), delims_.front() }; 
        }
    };
    template <typename Flow>
    auto operator()(Flow&& f) const {
        return SplitFlow<Flow>(std::forward<Flow>(f), delims_);
    }
};
inline SplitOp Split(std::string d){ 
    return SplitOp(std::move(d)); 
}

class SplitExpectedOp {
public:
    template <typename Flow>
    auto operator()(Flow&& f) const {
        using Exp  = typename std::decay_t<Flow>::value_type;
        using ValT = typename Exp::value_type;
        using ErrT = typename Exp::error_type;

        std::vector<ErrT>  errs;
        std::vector<ValT>  vals;

        for (auto&& e : f) {
            if (e.has_value()) 
                vals.push_back(std::move(e).value());
            else               
                errs.push_back(std::move(e).error());
        }
        return std::make_pair(AsDataFlow(std::move(errs)), AsDataFlow(std::move(vals)));
    }
};
inline SplitExpectedOp SplitExpected() { 
    return {}; 
}

template <typename Parser>
class SplitExpectedParsedOp {
    Parser parser_;
public:
    explicit SplitExpectedParsedOp(Parser p) : parser_(std::move(p)) {}

    template <typename Flow>
    auto operator()(Flow&& flow) const {
        using Raw = std::decay_t<decltype(*std::begin(flow))>;
        if constexpr (std::is_invocable_v<Parser, Raw>) {
            using Exp  = std::decay_t<std::invoke_result_t<Parser, Raw>>;
            using ValT = typename Exp::value_type;
            using ErrT = typename Exp::error_type;

            std::vector<ErrT> errs;
            std::vector<ValT> vals;

            for (auto&& x : flow) {
                Exp res = parser_(x);
                if (res.has_value()) 
                    vals.push_back(std::move(res.value()));
                else       
                    errs.push_back(std::move(res.error()));
            }
            return std::make_pair(AsDataFlow(std::move(errs)), AsDataFlow(std::move(vals)));
        }
        else {
            using Exp  = Raw;
            using ValT = typename Exp::value_type;
            using ErrT = typename Exp::error_type;

            std::vector<ErrT> errs;
            std::vector<ValT> vals;

            for (auto&& e : flow) {
                if (e.has_value()) 
                    vals.push_back(e.value());
                else           
                    errs.push_back(e.error());
            }
            return std::make_pair(AsDataFlow(std::move(errs)), AsDataFlow(std::move(vals)));
        }
    }
};

template <typename Parser>
auto SplitExpected(Parser p){
    return SplitExpectedParsedOp<std::decay_t<Parser>>(std::move(p));
}

template <typename Init, typename Agg, typename KeyEx>
class AggregateByKeyOp {
    Init init_; 
    Agg agg_; 
    KeyEx key_;
public:
    AggregateByKeyOp(Init i, Agg a, KeyEx k) : init_(std::move(i)), agg_(std::move(a)), key_(std::move(k)) {}

    template <typename Flow>
    class AggFlow {
        using FVal = typename std::decay_t<Flow>::value_type;
        using K    = std::invoke_result_t<KeyEx, const FVal&>;
        using pair = std::pair<K,Init>;
        std::vector<pair> res_;
    public:
        class Iterator {
            using base_it = typename std::vector<pair>::iterator;
            base_it it_;
        public:
            using iterator_category = std::input_iterator_tag;
            using value_type        = pair;
            using difference_type   = std::ptrdiff_t;
            using pointer           = value_type*;
            using reference         = value_type&;

            Iterator(base_it b) : it_(b) {}
            reference operator*() const { 
                return *it_; 
            }
            Iterator& operator++(){ 
                ++it_; 
                return *this; 
            }
            bool operator!=(Iterator const& o) const {
                return it_!=o.it_;
            }
        };

        AggFlow(Flow&& f, Init init, Agg agg, KeyEx k) {
            std::unordered_map<K,Init> mp;
            for (auto&& x : f) {
                K kk = k(x);
                if (mp.find(kk)==mp.end()) 
                    mp[kk] = init;
                agg(x, mp[kk]);
            }
            res_.reserve(mp.size());
            for (auto& kv : mp) 
                res_.push_back(kv);
        }

        Iterator begin() { 
            return { res_.begin() }; 
        }
        Iterator end() { 
            return { res_.end() }; 
        }
    };

    template <typename Flow>
    auto operator()(Flow&& f) const {
        return AggFlow<Flow>(std::forward<Flow>(f), init_, agg_, key_);
    }
};

template <typename I, typename A, typename K>
auto AggregateByKey(I i, A a, K k){
    return AggregateByKeyOp<I,A,K>(std::move(i), std::move(a), std::move(k));
}

template <typename Key, typename Value>
struct KV {
    using key_type   = Key;
    using value_type = Value;
    Key   key;
    Value value;
    bool operator==(KV const& o) const {
        return key==o.key && value==o.value;
    }
};

template <typename L, typename R>
struct JoinResult {
    L left;
    std::optional<R> right;
    bool operator==(JoinResult const& o) const {
        return left==o.left && right==o.right;
    }
};

template <typename RightFlow>
class JoinOp {
    RightFlow right_flow_;
public:
    explicit JoinOp(RightFlow&& rf) : right_flow_(std::forward<RightFlow>(rf)) {}
    template <typename LeftFlow>
    class JoinedSimple {
        LeftFlow left_; 
        RightFlow right_;
    public:
        using LV   = typename std::decay_t<LeftFlow>::value_type;
        using RV   = typename std::decay_t<RightFlow>::value_type;
        using LVal = typename LV::value_type;
        using RVal = typename RV::value_type;
        using value_type = JoinResult<LVal,RVal>;

        class Iterator {
            using Lit = decltype(std::begin(std::declval<LeftFlow&>()));
            using Rit = decltype(std::begin(std::declval<RightFlow&>()));
            Lit lit_, lend_;
            std::unordered_multimap<typename RV::key_type,RVal> mmap_;
            typename decltype(mmap_)::const_iterator rit_, rend_;

            void fillMap(Rit b, Rit e){
                for(; b!=e; ++b) 
                    mmap_.emplace(b->key,b->value);
            }

            void setRange(){
                if (lit_!=lend_){
                    auto pr = mmap_.equal_range(lit_->key);
                    rit_ = pr.first; 
                    rend_ = pr.second;
                }
            }
        public:
            Iterator(Lit b, Lit e, Rit rb, Rit re) : lit_(b), lend_(e) {
                fillMap(rb,re); setRange();
            }
            value_type operator*() const {
                if (rit_!=rend_) 
                    return { lit_->value, rit_->second };
                else             
                    return { lit_->value, std::nullopt };
            }
            Iterator& operator++(){
                if (rit_!=rend_){
                    ++rit_;
                    if (rit_==rend_){
                        ++lit_; 
                        setRange();
                    }
                } else {
                    ++lit_; 
                    setRange();
                }
                return *this;
            }
            bool operator!=(Iterator const& o) const {
                return lit_!=o.lit_;
            }
        };

        JoinedSimple(LeftFlow&& lf, RightFlow&& rf)
          : left_(std::forward<LeftFlow>(lf)), right_(std::forward<RightFlow>(rf)) {}

        Iterator begin(){
            return { std::begin(left_), std::end(left_),
                     std::begin(right_), std::end(right_) };
        }
        Iterator end(){
            return { std::end(left_), std::end(left_),
                     std::begin(right_), std::end(right_) };
        }
    };

    template <typename LeftFlow>
    auto operator()(LeftFlow&& lf) const {
        return JoinedSimple<LeftFlow>(
          std::forward<LeftFlow>(lf),
          right_flow_);
    }

    template <typename LEx, typename REx>
    class JoinWith {
        RightFlow right_;
        LEx lex_; REx rex_;
    public:
        JoinWith(RightFlow&& rf, LEx l, REx r)
          : right_(std::forward<RightFlow>(rf)), lex_(std::move(l)), rex_(std::move(r))
        {}

        template <typename LeftFlow>
        class Joined {
            LeftFlow left_;
            const RightFlow& right_;
            LEx lex_; REx rex_;
        public:
            using LV = typename std::decay_t<LeftFlow>::value_type;
            using RV = typename std::decay_t<RightFlow>::value_type;
            using LKey = std::invoke_result_t<LEx,const LV&>;
            using RKey = std::invoke_result_t<REx,const RV&>;
            using value_type = JoinResult<LV,RV>;

            class Iterator {
                using Lit = decltype(std::begin(std::declval<LeftFlow&>()));
                using Rit = decltype(std::begin(std::declval<RightFlow&>()));
                Lit lit_, lend_;
                std::unordered_multimap<RKey,RV> mmap_;
                typename decltype(mmap_)::const_iterator rit_, rend_;
                LEx lex_; 
                REx rex_;
                void fillMap(Rit b, Rit e){
                    for(; b!=e; ++b)
                        mmap_.emplace(std::invoke(rex_,*b), *b);
                }
                void setRange(){
                    if(lit_!=lend_){
                        auto k = std::invoke(lex_, *lit_);
                        auto pr = mmap_.equal_range(k);
                        rit_  = pr.first; 
                        rend_ = pr.second;
                    }
                }
            public:
                Iterator(Lit b,Lit e,Rit rb,Rit re,LEx l,REx r)
                  : lit_(b), lend_(e), lex_(std::move(l)), rex_(std::move(r)){
                    fillMap(rb,re); setRange();
                }
                value_type operator*() const {
                    if(rit_!=rend_) 
                        return { *lit_, rit_->second };
                    else            
                        return { *lit_, std::nullopt };
                }
                Iterator& operator++(){
                    if(rit_!=rend_){
                        ++rit_;
                        if(rit_==rend_){ 
                            ++lit_; 
                            setRange(); 
                        }
                    } else {
                        ++lit_; 
                        setRange();
                    }
                    return *this;
                }
                bool operator!=(Iterator const& o) const {
                    return lit_!=o.lit_;
                }
            };

            Joined(LeftFlow&& lf,const RightFlow& rf,LEx l,REx r)
              : left_(std::forward<LeftFlow>(lf))
              , right_(rf), lex_(std::move(l)), rex_(std::move(r)){}

            Iterator begin(){
                return { std::begin(left_), std::end(left_),
                         std::begin(right_), std::end(right_), lex_, rex_ };
            }
            Iterator end(){
                return { std::end(left_), std::end(left_),
                         std::begin(right_), std::end(right_), lex_, rex_ };
            }
        };

        template <typename LeftFlow>
        auto operator()(LeftFlow&& lf) const {
            return Joined<LeftFlow>(std::forward<LeftFlow>(lf),right_, lex_, rex_);
        }
    };

    template <typename LEx, typename REx>
    auto operator()(LEx l, REx r) const {
        return JoinWith<LEx,REx>(
          std::forward<RightFlow>(right_flow_),
          std::move(l), std::move(r));
    }
};

template <typename RF>
auto Join(RF&& rf) {
    return JoinOp<RF>(std::forward<RF>(rf));
}
template <typename RF, typename LE, typename RE>
auto Join(RF&& rf, LE l, RE r) {
    return JoinOp<RF>(std::forward<RF>(rf))(std::move(l), std::move(r));
}

class DirOp {
    std::filesystem::path path_;
    bool recursive_;
public:
    explicit DirOp(const std::filesystem::path& p, bool rec=false) : path_(p), recursive_(rec) {}

    class Iterator {
        std::filesystem::directory_iterator it_;
        std::queue<std::filesystem::path> sub_;
        bool recursive_;
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type        = std::filesystem::path;
        using difference_type   = std::ptrdiff_t;
        using pointer           = const value_type*;
        using reference         = const value_type&;

        Iterator() = default;
        Iterator(const std::filesystem::path& p, bool rec) : recursive_(rec){
            std::error_code ec;
            if(std::filesystem::exists(p,ec)){
                it_ = std::filesystem::directory_iterator(p,ec);
                if(!ec) advance();
            }
        }
        void advance(){
            while(it_!=std::filesystem::directory_iterator()){
                bool isDir = it_->is_directory();
                bool isSym = it_->is_symlink();
                if(recursive_ && isDir && !isSym)
                    sub_.push(it_->path());
                if(!recursive_||!isDir||isSym) 
                    break;
                ++it_;
            }
            if(it_==std::filesystem::directory_iterator() && !sub_.empty()){
                auto nxt=sub_.front(); 
                sub_.pop();
                std::error_code ec;
                it_ = std::filesystem::directory_iterator(nxt,ec);
                if(ec) 
                    it_ = {};
                advance();
            }
        }
        reference operator*() const { 
            return it_->path(); 
        }
        pointer operator->() const { 
            return &it_->path(); 
        }
        Iterator& operator++(){ 
            ++it_; 
            advance(); 
            return *this; 
        }
        bool operator!=(Iterator const& o) const {
            return it_!=o.it_;
        }
    };

    Iterator begin() const { 
        return {path_,recursive_}; 
    }
    Iterator end() const { 
        return {}; 
    }
};
inline DirOp Dir(const std::filesystem::path& p,bool rec=false){
    return DirOp(p,rec);
}

class OpenFilesOp {
public:
    template<typename Flow>
    class FileFlow {
        Flow flow_;
        using It = decltype(std::begin(std::declval<Flow&>()));
    public:
        class Iterator {
            It it_, end_;
            std::ifstream cur_;
            void advance(){
                cur_.close();
                while(it_!=end_){
                    cur_.open(it_->string());
                    if(cur_.is_open()) 
                        return;
                    ++it_;
                }
            }
        public:
            using iterator_category = std::input_iterator_tag;
            using value_type        = std::ifstream;
            using difference_type   = std::ptrdiff_t;
            using pointer           = value_type*;
            using reference         = value_type&;

            Iterator()=default;
            Iterator(It b,It e): it_(b), end_(e){ advance(); }
            std::ifstream& operator*(){ 
                return cur_; 
            }
            Iterator& operator++(){ 
                ++it_; 
                advance(); 
                return *this; 
            }
            bool operator!=(Iterator const& o) const{
                return it_!=o.it_;
            }
        };
        FileFlow(Flow&& f): flow_(std::forward<Flow>(f)){}
        Iterator begin(){ 
            return {std::begin(flow_), std::end(flow_)}; 
        }
        Iterator end()  { 
            return {std::end(flow_), std::end(flow_)}; 
        }
    };

    template<typename Flow>
    auto operator()(Flow&& f) const {
        return FileFlow<Flow>(std::forward<Flow>(f));
    }
};
inline OpenFilesOp OpenFiles(){ 
    return {}; 
}