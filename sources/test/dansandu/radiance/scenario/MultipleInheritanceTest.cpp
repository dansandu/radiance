#include "dansandu/radiance/library_export.hpp"
#include "dansandu/radiance/radiance.hpp"

#include <string>

class DANSANDU_RADIANCE_EXPORT Fixture
{
public:
    Fixture() : fixtureName_{"fixture"}
    {
    }

    virtual ~Fixture() noexcept = default;

protected:
    std::string fixtureName_;
};

// This is just a test to cover multiple inheritance.
// Please do not use multiple inheritance with test classes.
TEST_CLASS(MultipleInheritanceTest)
    , public Fixture
    {
    public:
        MultipleInheritanceTest() : testName_{"test"}
        {
        }

        TEST_METHOD(members_of_all_bases_are_accessible)
        {
            REQUIRE(fixtureName_ == "fixture");

            REQUIRE(testName_ == "test");
        }

    private:
        std::string testName_;
    };
