#pragma once
#include <optional>

enum class OpKind { Invoke, Response };
enum class Method { Push, Pop };

struct Operation {
    int thread_id;          // Identifier of the thread performing the operation
    OpKind kind;            // Invoke or Response
    Method method;          // Push or Pop
    int value;              // For Push: argument; for Pop Response: returned value; unused otherwise
    int op_id;              // Unique identifier to match invoke with its response
};
