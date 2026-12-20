# **Error Status**

Error status codes represent the result of an operation.

- **Non-negative (**`>= 0`**):** Operation completed successfully.
- **Negative (**`< 0`**):** An error occurred.

## **Status Codes**

| Code | Description                                                                                            |
| ---- | ------------------------------------------------------------------------------------------------------ |
| `0`  | Operation completed successfully (OK).                                                                 |
| `1`  | An exception was triggered during execution.                                                           |
| `-1` | The program counter reached an unmapped memory address.                                                |
| `-2` | The instruction at the program counter does not match the expected ahead-of-time compiled instruction. |
