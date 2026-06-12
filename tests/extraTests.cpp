#include <gtest/gtest.h>
#include <lib/interpreter.h>

inline bool run(const char* src, std::ostringstream& out)
{
    std::istringstream in(src);
    return interpret(in, out);
}

TEST(StringIndexSlice, Basic)                      // #1
{
    const char* code = R"(
        s = "abcdef"
        print(s[0])
        print(s[3])
        print(s[-1])
        print(s[:3])
        print(s[3:])
        print(s[1:5:2])
        print(s[::-1])
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "adfabcdefbdfedcba");
}

TEST(StringIndexSlice, Edge)                       // #2
{
    const char* code = R"(
        s = "xyz"
        try print(s[5]) end try          
        print(s[0:10])
        print(s[-10:2])
        print(s[1:1])
        print(s[::-2])
    )";

    std::ostringstream out;
    EXPECT_FALSE(run(code, out));    
}

TEST(ListIndexSlice, Basic)                        // #3
{
    const char* code = R"(
        a = [10,20,30,40]
        print(a[0])
        print(a[-2])
        print(a[1:4])
        print(a[:3])
        print(a[::2])
        print(a[3:0:-1])
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(
        out.str(),
        "1030[20,30,40][10,20,30][10,30][40,30,20]"
    );
}

TEST(ListIndexSlice, Mutation)                     // #4
{
    const char* code = R"(
        lst = [1,2,3]
        lst[1] = 99
        print(lst)
        lst = [5,6,7]
        lst[::2] = [100,200]      
    )";

    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
}

TEST(StringOps, ConcatMinusRepeat)                 // #5
{
    const char* code = R"(
        print("a" + "b")
        print("hello" - "lo")
        print("yo" * 3)
        print("ha" * 2.7)
        print("ab" * 0)
        print("empty" - "x")                    
    )";

    std::ostringstream out;
    EXPECT_FALSE(run(code, out));                   
}

TEST(SliceEdgeCases, NegStepOmitted)               // #6
{
    const char* code = R"(
        s = "abcdef"
        print(s[::-2])
        l = [1,2,3,4,5]
        print(l[4:0:-2])
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "fdb[5,3]");
}

TEST(LexerEdgeCases, DoubleSlashInString)          // #7
{
    const char* code = R"(
        txt = "// not a comment"
        print(txt)
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "// not a comment");
}

TEST(NumberParsing, ExponentPlus)                  // #8
{
    const char* code = R"( print(5E+2) )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "500");
}

TEST(NullComparisons, Basics)                      // #9
{
    const char* code = R"(
        print(nil == nil)
        print(nil != nil)
        print(nil == 0)
        print(nil != 0)
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "truefalsefalsetrue");
}

TEST(FunctionScopes, NoClosure)                    // #10
{
    const char* code = R"(
        outer = function()
            x = 42
            inner = function()
                print(x)
            end function
            inner()
        end function

        outer()
    )";

    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
    EXPECT_TRUE(out.str().empty());
}

TEST(StandardLib, RangeNegativeStep)               // #11
{
    const char* code = R"( 
        r = range(10, 0, -3)
        print(r) 
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "[10,7,4,1]");
}

TEST(ListRepeat, FloatFactor)                      // #12
{
    const char* code = R"(
        l = [9]
        print(l * 2.7)
        big = [0] * 0.9
        print(len(big))
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "[9,9]0");
}

TEST(ListAlias, SharedReference)                   // #13
{
    const char* code = R"(
        a = [1,2]
        b = a
        b[0] = 99
        print(a[0])
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "99");
}

TEST(SortMixedTypes, Survive)                      // #14
{
    const char* code = R"(
        mix = [2, "x"]
        sort(mix)
        print(1)
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "1");
}

TEST(SliceEdgeCases, ZeroStep)                     // #15
{
    const char* code = R"( 
        s = "abc"
        print(s[::0]) 
    )";

    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
}

TEST(StringRepeat, NegativeFactor)                 // #16
{
    const char* code = R"( 
        print("a" * -2) 
    )";

    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
}

TEST(FunctionValues, PassAlias)                    // #17
{
    const char* code = R"(
        add = function(x, y)
            return x + y
        end function
        calc = add
        print(calc(2, 3))
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "5");
}

TEST(OperatorPrecedence, PowRightAssoc)            // #18
{
    const char* code = R"(
        print(2 + 3 * 4)
        print((2 + 3) * 4)
        print(2 * 3 ^ 2)
        print(2 ^ 3 ^ 2)
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "142018512");
}

TEST(ControlFlow, BreakOutsideLoop)                // #21
{
    const char* code = R"( break )";
    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
    EXPECT_TRUE(out.str().empty());
}

TEST(ControlFlow, ContinueOutsideLoop)             // #22
{
    const char* code = R"( continue )";
    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
}

TEST(RangeStepZero, MustFail)                      // #23
{
    const char* code = R"( range(0, 10, 0) )";
    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
}

TEST(RandomEdge, UpperBoundExclusive)              // #24
{
    std::ostringstream prog;
    prog << "for i in range(0, 200, 1)\n";
    prog << "  if rnd(5) >= 5 then print(\"BAD\") end if\n";
    prog << "end for\n";

    std::ostringstream out;
    ASSERT_TRUE(run(prog.str().c_str(), out));
    EXPECT_EQ(out.str().find("BAD"), std::string::npos);
}

TEST(ParseNum, SpacesAndExponentPlus)              // #25
{
    const char* code = R"(
        print(parse_num(" 1.2e+3 "))
        print(parse_num("1e-1"))
        print(parse_num("garbage"))
    )";

    std::ostringstream out;
    ASSERT_TRUE(run(code, out));
    EXPECT_EQ(out.str(), "12000.1nil");
}

TEST(ArithmeticWithNil, MustFail)                  // #26
{
    const char* code = R"( a = nil + 1 )";
    std::ostringstream out;
    EXPECT_FALSE(run(code, out));
}
