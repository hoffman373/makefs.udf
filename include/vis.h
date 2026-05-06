/* Redirect BSD <vis.h> to libbsd's explicit path, which works without the
 * libbsd overlay include flags. */
#pragma once
#include <bsd/vis.h>
