/* SPDX-License-Identifier: Apache-2.0 */
#include <thrift/c11/thrift.h>
#include <stdio.h>

int main(void)
{
    return puts(thrift_status_string(THRIFT_OK)) == EOF;
}
