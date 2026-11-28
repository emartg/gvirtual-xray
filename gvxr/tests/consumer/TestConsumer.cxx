/*

Copyright (c) 2024 - present, Prof Franck P. Vidal (franck.vidal@stfc.ac.uk), United Kingdom Research and Innovation, all rights reserved.
Copyright (c) 2026-present, Eric Martínez Gamero, Universidad Rey Juan Carlos,
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
this list of conditions and the following disclaimer in the documentation and/or
other materials provided with the distribution.

3. Neither the name of the Bangor University nor the names of its contributors
may be used to endorse or promote products derived from this software without
specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*/


/**
********************************************************************************
*
*   @file       TestConsumer.cxx
*
*   @brief      Consumer test: use the core library of gVirtualXRay from another project. It needs
*               the headers and the preprocessor definitions that the target exports, and it links to
*               the library and to its dependencies. No OpenGL context is needed.
*
*   @author     Eric Martínez Gamero
*
*   License
*   BSD 3-Clause License.
*
*   For details on use and redistribution please refer
*   to http://opensource.org/licenses/BSD-3-Clause
*/


//******************************************************************************
//  Include
//******************************************************************************
#include <iostream>
#include <map>
#include <string>

#ifndef GVXR_GVIRTUALXRAY_CONFIG_H
#include "gVirtualXRay/gVirtualXRayConfig.h"
#endif

#ifndef GVXR_MIXTURE_H
#include "gVirtualXRay/Mixture.h"
#endif


#ifdef HAS_GLEW
// The version of the GLEW that the target links (GlewVersion.cxx)
const char* getGlewVersion();
#endif


//******************************************************************************
//  Name space
//******************************************************************************
using namespace gVirtualXRay;


//----------
int main()
//----------
{
    // Hydrogen, helium, lithium, and beryllium with the weights of TestMixture
    std::map<int, double> weight_set;

    weight_set[1] = 1.0;
    weight_set[2] = 2.0;
    weight_set[3] = 1.0;
    weight_set[4] = 2.0;

    Mixture mixture(weight_set);

    if (mixture.getLabel() != "H17He33Li17Be33")
    {
        std::cerr << "[ERROR] Unexpected label of the mixture: " << mixture.getLabel() << std::endl;
        return 1;
    }

    if (!(mixture.getMolarMass() > 0.0))
    {
        std::cerr << "[ERROR] The molar mass of the mixture is not positive" << std::endl;
        return 1;
    }

#ifdef HAS_GLEW
    // The GLEW that the target links (static, or shared with GLEW_USE_STATIC_LIBS OFF): its version needs no OpenGL context
    const char* p_glew_version = getGlewVersion();

    if (!p_glew_version)
    {
        std::cerr << "[ERROR] GLEW gives no version" << std::endl;
        return 1;
    }

    std::cout << "GLEW " << p_glew_version << std::endl;
#endif

    std::cout << "gVirtualXRay " << gVirtualXRay_VERSION_MAJOR << "." << gVirtualXRay_VERSION_MINOR << "."
              << gVirtualXRay_VERSION_PATCH << ": mixture " << mixture.getLabel() << ", molar mass "
              << mixture.getMolarMass() << std::endl;

    return 0;
}
