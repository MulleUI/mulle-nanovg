//
// main-linux-gl-stops.c - multi stop linear gradients
//
// Renders a few multi stop gradients into an offscreen framebuffer and writes
// gradient-stops.png. Runs headless, Xvfb is enough.
//

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define GLFW_INCLUDE_ES3
#include <GLFW/glfw3.h>

#define NANOVG_GLES3_IMPLEMENTATION
#include <nanovg.h>
#include <nanovg_gl.h>
#include <nanovg_gl_utils.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define LUT_WIDTH   256
#define MAX_LUTS    16

static int   luts[ MAX_LUTS];
static int   nluts;


static int   createLUT( NVGcontext *vg, NVGcolor *colors, float *stops, int nstops)
{
   int   lut;

   lut = nvgCreateGradientLUT( vg, colors, stops, nstops, LUT_WIDTH);
   if( lut && nluts < MAX_LUTS)
      luts[ nluts++] = lut;
   return( lut);
}


static void   panel( NVGcontext *vg, float x, float y, float w, float h)
{
   nvgBeginPath( vg);
   nvgRoundedRect( vg, x, y, w, h, 8.0f);
   nvgFillColor( vg, nvgRGBA( 38, 38, 44, 255));
   nvgFill( vg);

   nvgBeginPath( vg);
   nvgRoundedRect( vg, x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 8.0f);
   nvgStrokeWidth( vg, 1.0f);
   nvgStrokeColor( vg, nvgRGBA( 70, 70, 80, 255));
   nvgStroke( vg);
}


static void   fillStops( NVGcontext *vg, float x, float y, float w, float h,
                         float ex, float ey, NVGcolor *colors, float *stops, int nstops)
{
   NVGpaint   paint;
   int        lut;

   lut = createLUT( vg, colors, stops, nstops);
   if( ! lut)
      return;

   paint = nvgLinearGradientLUT( vg, x, y, ex, ey, lut);

   // Rounded, not plain: this reproduces the AA fringe along a corner arc,
   // which is where the multi stop pill shows stray pixels.
   nvgBeginPath( vg);
   nvgRoundedRect( vg, x, y, w, h, 10.0f);
   nvgFillPaint( vg, paint);
   nvgFill( vg);
}


static void   strokeStops( NVGcontext *vg, float x, float y, float w, float h,
                           NVGcolor *colors, float *stops, int nstops)
{
   NVGpaint   paint;
   int        lut;

   lut = createLUT( vg, colors, stops, nstops);
   if( ! lut)
      return;

   paint = nvgLinearGradientLUT( vg, x, y, x + w, y + h, lut);

   nvgBeginPath( vg);
   nvgRoundedRect( vg, x, y, w, h, 24.0f);
   nvgStrokeWidth( vg, 20.0f);
   nvgStrokePaint( vg, paint);
   nvgStroke( vg);
}


static void   drawScene( NVGcontext *vg, float width)
{
   float      cw;
   float      ch;
   float      gap;
   float      margin;
   float      x;
   float      y;
   NVGcolor   colors[ 8];
   float      stops[ 8];

   margin = 20.0f;
   gap    = 12.0f;
   cw     = (width - 2.0f * margin - 2.0f * gap) / 3.0f;
   ch     = 210.0f;

   // 1: five stops, horizontal
   x = margin;
   y = margin;
   panel( vg, x, y, cw, ch);
   colors[ 0] = nvgRGB( 230, 60, 60);
   colors[ 1] = nvgRGB( 240, 190, 60);
   colors[ 2] = nvgRGB( 90, 200, 90);
   colors[ 3] = nvgRGB( 70, 190, 220);
   colors[ 4] = nvgRGB( 80, 90, 220);
   stops[ 0] = 0.0f;
   stops[ 1] = 0.25f;
   stops[ 2] = 0.5f;
   stops[ 3] = 0.75f;
   stops[ 4] = 1.0f;
   fillStops( vg, x + 12.0f, y + 12.0f, cw - 24.0f, ch - 24.0f,
              x + cw - 12.0f, y + 12.0f, colors, stops, 5);

   // 2: seven stops, vertical
   x = margin + cw + gap;
   panel( vg, x, y, cw, ch);
   colors[ 0] = nvgRGB( 255, 40, 40);
   colors[ 1] = nvgRGB( 255, 140, 30);
   colors[ 2] = nvgRGB( 250, 240, 60);
   colors[ 3] = nvgRGB( 60, 200, 100);
   colors[ 4] = nvgRGB( 40, 180, 240);
   colors[ 5] = nvgRGB( 90, 60, 200);
   colors[ 6] = nvgRGB( 210, 60, 190);
   stops[ 0] = 0.0f;
   stops[ 1] = 0.1666f;
   stops[ 2] = 0.3333f;
   stops[ 3] = 0.5f;
   stops[ 4] = 0.6666f;
   stops[ 5] = 0.8333f;
   stops[ 6] = 1.0f;
   fillStops( vg, x + 12.0f, y + 12.0f, cw - 24.0f, ch - 24.0f,
              x + 12.0f, y + 12.0f + ch - 24.0f, colors, stops, 7);

   // 3: same five colors, but the plain two color gradient for comparison
   x = margin + 2.0f * (cw + gap);
   panel( vg, x, y, cw, ch);
   nvgBeginPath( vg);
   nvgRect( vg, x + 12.0f, y + 12.0f, cw - 24.0f, ch - 24.0f);
   nvgFillPaint( vg, nvgLinearGradient( vg, x + 12.0f, y + 12.0f, x + cw - 12.0f, y + 12.0f,
                                        nvgRGB( 230, 60, 60), nvgRGB( 80, 90, 220)));
   nvgFill( vg);

   // 4: three stops diagonal, with alpha
   x = margin;
   y = margin + ch + gap;
   panel( vg, x, y, cw, ch);
   colors[ 0] = nvgRGBA( 255, 255, 255, 255);
   colors[ 1] = nvgRGBA( 255, 70, 130, 130);
   colors[ 2] = nvgRGBA( 20, 20, 40, 255);
   stops[ 0] = 0.0f;
   stops[ 1] = 0.45f;
   stops[ 2] = 1.0f;
   fillStops( vg, x + 12.0f, y + 12.0f, cw - 24.0f, ch - 24.0f,
              x + cw - 12.0f, y + ch - 12.0f, colors, stops, 3);

   // 5: hard stops, coincident offsets
   x = margin + cw + gap;
   panel( vg, x, y, cw, ch);
   colors[ 0] = nvgRGB( 30, 30, 36);
   colors[ 1] = nvgRGB( 30, 30, 36);
   colors[ 2] = nvgRGB( 230, 200, 90);
   colors[ 3] = nvgRGB( 230, 200, 90);
   colors[ 4] = nvgRGB( 70, 130, 230);
   colors[ 5] = nvgRGB( 70, 130, 230);
   stops[ 0] = 0.0f;
   stops[ 1] = 0.3333f;
   stops[ 2] = 0.3333f;
   stops[ 3] = 0.6666f;
   stops[ 4] = 0.6666f;
   stops[ 5] = 1.0f;
   fillStops( vg, x + 12.0f, y + 12.0f, cw - 24.0f, ch - 24.0f,
              x + cw - 12.0f, y + 12.0f, colors, stops, 6);

   // 6: the five stop ramp as a thick stroke
   x = margin + 2.0f * (cw + gap);
   panel( vg, x, y, cw, ch);
   colors[ 0] = nvgRGB( 230, 60, 60);
   colors[ 1] = nvgRGB( 240, 190, 60);
   colors[ 2] = nvgRGB( 90, 200, 90);
   colors[ 3] = nvgRGB( 70, 190, 220);
   colors[ 4] = nvgRGB( 80, 90, 220);
   stops[ 0] = 0.0f;
   stops[ 1] = 0.25f;
   stops[ 2] = 0.5f;
   stops[ 3] = 0.75f;
   stops[ 4] = 1.0f;
   strokeStops( vg, x + 30.0f, y + 40.0f, cw - 60.0f, ch - 80.0f, colors, stops, 5);
}


int   main( void)
{
   GLFWwindow      *window;
   NVGcontext      *vg;
   NVGframebuffer  fb;
   unsigned char   *pixels;
   int             fboHeight;
   int             fboWidth;
   int             i;

   fboWidth  = 780;
   fboHeight = 464;

   if( ! glfwInit())
   {
      printf( "Failed to init GLFW.\n");
      return( 1);
   }

   glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, 3);
   glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, 0);
   glfwWindowHint( GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
   glfwWindowHint( GLFW_VISIBLE, GLFW_FALSE);

   window = glfwCreateWindow( 100, 100, "Gradient Stops", NULL, NULL);
   if( ! window)
   {
      printf( "Could not create window.\n");
      glfwTerminate();
      return( 1);
   }
   glfwMakeContextCurrent( window);

   vg = nvgCreateGLES3( NVG_ANTIALIAS | NVG_STENCIL_STROKES);
   if( ! vg)
   {
      printf( "Could not init nanovg.\n");
      glfwTerminate();
      return( 1);
   }

   fb = nvgluCreateFramebuffer( vg, fboWidth, fboHeight, 0);
   if( ! fb)
   {
      printf( "Could not create FBO.\n");
      nvgDeleteGLES3( vg);
      glfwTerminate();
      return( 1);
   }

   nvgluBindFramebuffer( fb);
   glViewport( 0, 0, fboWidth, fboHeight);
   glClearColor( 0.09f, 0.09f, 0.11f, 1.0f);
   glClear( GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

   nvgBeginFrame( vg, fboWidth, fboHeight, 1.0f);
   drawScene( vg, (float) fboWidth);
   nvgEndFrame( vg);

   pixels = malloc( (size_t) fboWidth * fboHeight * 4);
   if( ! pixels)
   {
      printf( "Could not allocate pixels.\n");
      return( 1);
   }

   glnvgReadPixels( vg, fb, 0, 0, fboWidth, fboHeight, pixels);
   nvgluBindFramebuffer( NULL);

   stbi_write_png( "gradient-stops.png", fboWidth, fboHeight, 4,
                   pixels + (fboHeight - 1) * fboWidth * 4, -fboWidth * 4);

   for( i = 0; i < nluts; i++)
      nvgDeleteImage( vg, luts[ i]);

   free( pixels);
   nvgluDeleteFramebuffer( fb);
   nvgDeleteGLES3( vg);
   glfwTerminate();

   printf( "Wrote gradient-stops.png\n");
   return( 0);
}
