#pragma once

#include "dansandu/radiance/common.hpp"
#include "dansandu/radiance/representation.hpp"
#include "dansandu/radiance/utility.hpp"

#include <string>

namespace dansandu::radiance::binding
{

template<typename T>
struct ArgumentBinding
{
    const T* argument;
    std::string representation;
};

template<typename T, typename U>
auto operator==(const ArgumentBinding<T>& first, const ArgumentBinding<U>& second)
{
    return BindingEvaluation{
        .assertionVariant =
            BinaryAssertion{
                .firstRepresentation = first.representation,
                .secondRepresentation = second.representation,
                .operation = "=="
            },
        .assertionSuccess = static_cast<bool>(*first.argument == *second.argument),
    };
}

template<typename T, typename U>
auto operator!=(const ArgumentBinding<T>& first, const ArgumentBinding<U>& second)
{
    return BindingEvaluation{
        .assertionVariant =
            BinaryAssertion{
                .firstRepresentation = first.representation,
                .secondRepresentation = second.representation,
                .operation = "!=",
            },
        .assertionSuccess = static_cast<bool>(*first.argument != *second.argument),
    };
}

template<typename T, typename U>
auto operator<(const ArgumentBinding<T>& first, const ArgumentBinding<U>& second)
{
    return BindingEvaluation{
        .assertionVariant =
            BinaryAssertion{
                .firstRepresentation = first.representation,
                .secondRepresentation = second.representation,
                .operation = "<",
            },
        .assertionSuccess = static_cast<bool>(*first.argument < *second.argument),
    };
}

template<typename T, typename U>
auto operator<=(const ArgumentBinding<T>& first, const ArgumentBinding<U>& second)
{
    return BindingEvaluation{
        .assertionVariant =
            BinaryAssertion{
                .firstRepresentation = first.representation,
                .secondRepresentation = second.representation,
                .operation = "<=",
            },
        .assertionSuccess = static_cast<bool>(*first.argument <= *second.argument),
    };
}

template<typename T, typename U>
auto operator>(const ArgumentBinding<T>& first, const ArgumentBinding<U>& second)
{
    return BindingEvaluation{
        .assertionVariant =
            BinaryAssertion{
                .firstRepresentation = first.representation,
                .secondRepresentation = second.representation,
                .operation = ">",
            },
        .assertionSuccess = static_cast<bool>(*first.argument > *second.argument),
    };
}

template<typename T, typename U>
auto operator>=(const ArgumentBinding<T>& first, const ArgumentBinding<U>& second)
{
    return BindingEvaluation{
        .assertionVariant =
            BinaryAssertion{
                .firstRepresentation = first.representation,
                .secondRepresentation = second.representation,
                .operation = ">=",
            },
        .assertionSuccess = static_cast<bool>(*first.argument >= *second.argument),
    };
}

struct ArgumentBinder
{
};

template<typename T>
auto operator<<(const ArgumentBinder, const T& argument)
{
    return ArgumentBinding<T>{
        .argument = &argument, .representation = dansandu::radiance::representation::represent(argument)
    };
}

template<typename T>
auto operator>>(const T& argument, const ArgumentBinder binder)
{
    return binder << argument;
}

template<typename T>
auto operator>>(const ArgumentBinding<T>& binding, const ArgumentBinder)
{
    return BindingEvaluation{
        .assertionVariant =
            UnaryAssertion{
                .representation = binding.representation,
            },
        .assertionSuccess = static_cast<bool>(*binding.argument)
    };
}

}
