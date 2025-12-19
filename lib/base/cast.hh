/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef CAST_HH
#define CAST_HH

#define DCAST(v,t) dynamic_cast<t>(v)

#if !defined(UNSAFE_CAST)
#define CAST(v,t) DCAST(v,t)
#else
#define CAST(v,t) static_cast<t>(v)
#endif

#endif
