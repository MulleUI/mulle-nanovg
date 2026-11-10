//
// Tests nvgPush / nvgPop against a stub render backend.
//
// The outer frame leaves an unfinished path behind, pushes a sub-frame,
// draws into it and pops. Afterwards the transform, the viewport, the state
// stack and the unfinished path of the outer frame must all be intact.
//
// Misuse (pop without push, too deep nesting, push without an active frame,
// push in a path or font context) must abort in all builds, so those run in a
// forked child.
//
#include <mulle-nanovg/nanovg.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#if ! defined( _WIN32)
# include <unistd.h>
# include <signal.h>
# include <sys/wait.h>
#endif


#define NVG_TEST_CSTATES   32     // same as NVG_MAX_STATES
#define NVG_TEST_WINDOW    100.f
#define NVG_TEST_LAYER     40.f


static int    fillCalls;
static int    strokeCalls;
static float  lastBounds[ 4];
static float  lastViewport[ 3];


static int   renderCreate( void *uptr)
{
   return( 1);
}

static int   renderCreateTexture( void *uptr, int type, int w, int h, int flags, const unsigned char *data)
{
   return( 1);
}

static int   renderDeleteTexture( void *uptr, int image)
{
   return( 1);
}

static int   renderUpdateTexture( void *uptr, int image, int x, int y, int w, int h, const unsigned char *data)
{
   return( 1);
}

static int   renderGetTextureSize( void *uptr, int image, int *w, int *h)
{
   *w = 0;
   *h = 0;
   return( 1);
}

static void  renderViewport( void *uptr, float width, float height, float devicePixelRatio)
{
   lastViewport[ 0] = width;
   lastViewport[ 1] = height;
   lastViewport[ 2] = devicePixelRatio;
}

static void  renderCancel( void *uptr)
{
}

static void  renderFlush( void *uptr)
{
}

static void  renderFill( void *uptr, NVGpaint *paint, NVGcompositeOperationState compositeOperation,
                         NVGscissor *scissor, float fringe, const float *bounds,
                         const NVGpath *paths, int npaths)
{
   ++fillCalls;
   memcpy( lastBounds, bounds, sizeof( lastBounds));
}

static void  renderStroke( void *uptr, NVGpaint *paint, NVGcompositeOperationState compositeOperation,
                           NVGscissor *scissor, float fringe, float strokeWidth,
                           const NVGpath *paths, int npaths)
{
   ++strokeCalls;
}

static void  renderTriangles( void *uptr, NVGpaint *paint, NVGcompositeOperationState compositeOperation,
                              NVGscissor *scissor, const NVGvertex *verts, int nverts, float fringe)
{
}

static void  renderDelete( void *uptr)
{
}

static int   renderDefineTexture( void *uptr, int w, int h, int type, int flags, void *texture)
{
   return( 1);
}

static int   renderForgetTexture( void *uptr, int image)
{
   return( 1);
}

static int   renderGetTextureInfo( void *uptr, int image, int *type, int *flags, void **texture)
{
   return( 1);
}

static int   renderValidatePaintTexture( void *uptr, int image)
{
   return( 1);
}


static void  initParams( NVGparams *params, enum NVGcontextType contextType)
{
   memset( params, 0, sizeof( *params));

   params->contextType                = contextType;
   params->cStates                    = NVG_TEST_CSTATES;
   params->edgeAntiAlias              = 1;
   params->renderCreate               = renderCreate;
   params->renderCreateTexture        = renderCreateTexture;
   params->renderDeleteTexture        = renderDeleteTexture;
   params->renderUpdateTexture        = renderUpdateTexture;
   params->renderGetTextureSize       = renderGetTextureSize;
   params->renderViewport             = renderViewport;
   params->renderCancel               = renderCancel;
   params->renderFlush                = renderFlush;
   params->renderFill                 = renderFill;
   params->renderStroke               = renderStroke;
   params->renderTriangles            = renderTriangles;
   params->renderDelete               = renderDelete;
   params->renderDefineTexture        = renderDefineTexture;
   params->renderForgetTexture        = renderForgetTexture;
   params->renderGetTextureInfo       = renderGetTextureInfo;
   params->renderValidatePaintTexture = renderValidatePaintTexture;
}


static NVGcontext   *makeContext( enum NVGcontextType contextType)
{
   NVGparams   params;

   initParams( &params, contextType);
   return( nvgCreateInternal( &params));
}


static int   failed( char *reason)
{
   fprintf( stderr, "failed: %s\n", reason);
   return( 1);
}


static int   isEqual( float a, float b)
{
   return( fabsf( a - b) < 0.001f);
}


// The abort messages are expected, they must not end up in the test output
static void  silenceStderr( void)
{
   FILE   *f;

   f = freopen( "/dev/null", "w", stderr);
   (void) f;
}


static int   testRestore( void)
{
   NVGcontext  *ctx;
   float        xformBefore[ 6];
   float        xformAfter[ 6];
   float        xformIdentity[ 6] = { 1.f, 0.f, 0.f, 1.f, 0.f, 0.f};

   ctx = makeContext( NVG_FULL_CONTEXT);
   if( ! ctx)
      return( failed( "could not create context"));

   nvgBeginFrame( ctx, NVG_TEST_WINDOW, NVG_TEST_WINDOW, 1.f);
   if( ! isEqual( lastViewport[ 0], NVG_TEST_WINDOW))
   {
      nvgDeleteInternal( ctx);
      return( failed( "begin frame did not set the viewport"));
   }

   // a path that is left unfinished across the push
   nvgBeginPath( ctx);
   nvgRect( ctx, 10.f, 10.f, 20.f, 20.f);

   nvgTranslate( ctx, 50.f, 50.f);
   nvgCurrentTransform( ctx, xformBefore);

   fillCalls = 0;
   nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 2.f);

   if( ! isEqual( lastViewport[ 0], NVG_TEST_LAYER) || ! isEqual( lastViewport[ 2], 2.f))
   {
      nvgDeleteInternal( ctx);
      return( failed( "push did not set the viewport"));
   }

   // the sub-frame starts from a clean state, not from the outer transform
   nvgCurrentTransform( ctx, xformAfter);
   if( memcmp( xformAfter, xformIdentity, sizeof( xformAfter)))
   {
      nvgDeleteInternal( ctx);
      return( failed( "sub-frame inherited the outer transform"));
   }

   nvgBeginPath( ctx);
   nvgRect( ctx, 0.f, 0.f, 5.f, 5.f);
   nvgFillColor( ctx, nvgRGBA( 255, 0, 0, 255));
   nvgFill( ctx);
   if( fillCalls != 1)
   {
      nvgDeleteInternal( ctx);
      return( failed( "sub-frame fill reached the backend"));
   }
   if( ! isEqual( lastBounds[ 0], 0.f) || ! isEqual( lastBounds[ 2], 5.f))
   {
      nvgDeleteInternal( ctx);
      return( failed( "sub-frame bounds are wrong"));
   }

   nvgPop( ctx);

   if( ! isEqual( lastViewport[ 0], NVG_TEST_WINDOW) || ! isEqual( lastViewport[ 2], 1.f))
   {
      nvgDeleteInternal( ctx);
      return( failed( "pop did not restore the viewport"));
   }

   nvgCurrentTransform( ctx, xformAfter);
   if( memcmp( xformBefore, xformAfter, sizeof( xformBefore)))
   {
      nvgDeleteInternal( ctx);
      return( failed( "pop did not restore the transform"));
   }

   // the unfinished outer path is still there, with its geometry intact
   // (bounds reach the backend in frame-local coordinates: 10..30)
   fillCalls = 0;
   nvgFill( ctx);
   if( fillCalls != 1)
   {
      nvgDeleteInternal( ctx);
      return( failed( "outer path was lost by push/pop"));
   }
   if( ! isEqual( lastBounds[ 0], 10.f) || ! isEqual( lastBounds[ 1], 10.f) ||
       ! isEqual( lastBounds[ 2], 30.f) || ! isEqual( lastBounds[ 3], 30.f))
   {
      nvgDeleteInternal( ctx);
      return( failed( "outer path bounds are wrong"));
   }

   // the state stack is balanced again, this must not underflow
   nvgSave( ctx);
   nvgRestore( ctx);

   // nesting, and a second push after the first store was freed
   nvgPush( ctx, 20.f, 20.f, 1.f);
   nvgPush( ctx, 10.f, 10.f, 1.f);
   if( ! isEqual( lastViewport[ 0], 10.f))
   {
      nvgDeleteInternal( ctx);
      return( failed( "nested push did not set the viewport"));
   }
   nvgPop( ctx);
   nvgPop( ctx);
   if( ! isEqual( lastViewport[ 0], NVG_TEST_WINDOW))
   {
      nvgDeleteInternal( ctx);
      return( failed( "nested pops did not restore the viewport"));
   }

   nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 1.f);
   nvgBeginPath( ctx);
   nvgRect( ctx, 0.f, 0.f, 3.f, 3.f);
   nvgFill( ctx);
   nvgPop( ctx);

   nvgEndFrame( ctx);
   nvgDeleteInternal( ctx);
   return( 0);
}


// A context that is deleted with frames still open must free their stores,
// not leak them and not free anything twice.
static int   testDeleteWithOpenFrame( void)
{
   NVGcontext  *ctx;

   ctx = makeContext( NVG_FULL_CONTEXT);
   if( ! ctx)
      return( failed( "could not create context for open frame"));

   nvgBeginFrame( ctx, NVG_TEST_WINDOW, NVG_TEST_WINDOW, 1.f);
   nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 2.f);
   nvgPush( ctx, 10.f, 10.f, 1.f);

   nvgDeleteInternal( ctx);
   return( 0);
}


#if ! defined( _WIN32)

static int   expectAbort( char *description, enum NVGcontextType contextType,
                          void (*test)( NVGcontext *ctx))
{
   NVGcontext  *ctx;
   pid_t        pid;
   int          status;

   fflush( stdout);

   pid = fork();
   if( pid < 0)
      return( failed( "fork failed"));

   if( pid == 0)
   {
      silenceStderr();
      ctx = makeContext( contextType);
      if( ! ctx)
         _exit( 1);
      test( ctx);
      _exit( 0);
   }

   if( waitpid( pid, &status, 0) != pid)
      return( failed( "waitpid failed"));

   if( ! WIFSIGNALED( status) || WTERMSIG( status) != SIGABRT)
   {
      fprintf( stderr, "failed: %s did not abort\n", description);
      return( 1);
   }
   return( 0);
}


static void  popWithoutPush( NVGcontext *ctx)
{
   nvgBeginFrame( ctx, NVG_TEST_WINDOW, NVG_TEST_WINDOW, 1.f);
   nvgPop( ctx);
}

static void  pushTooDeep( NVGcontext *ctx)
{
   int   i;

   nvgBeginFrame( ctx, NVG_TEST_WINDOW, NVG_TEST_WINDOW, 1.f);
   for( i = 0; i <= NVG_MAX_FRAMES; i++)
      nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 1.f);
}

static void  pushInPathContext( NVGcontext *ctx)
{
   nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 1.f);
}

static void  pushInFontContext( NVGcontext *ctx)
{
   nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 1.f);
}

static void  pushWithoutFrame( NVGcontext *ctx)
{
   nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 1.f);
}

#endif


int   main( int argc, char *argv[])
{
#if ! defined( _WIN32)
   NVGcontext   *ctx;
   int           i;
#endif

   if( testRestore())
      return( 1);
   if( testDeleteWithOpenFrame())
      return( 1);

#if ! defined( _WIN32)

   if( expectAbort( "pop without push", NVG_FULL_CONTEXT, popWithoutPush))
      return( 1);

   if( expectAbort( "push too deep", NVG_FULL_CONTEXT, pushTooDeep))
      return( 1);

   // no viewport, so pop could not reinstate one
   if( expectAbort( "push without a frame", NVG_FULL_CONTEXT, pushWithoutFrame))
      return( 1);

   // neither of these contexts has frame support
   if( expectAbort( "push in a path context", NVG_PATH_CONTEXT, pushInPathContext))
      return( 1);

   if( expectAbort( "push in a font context", NVG_FONT_CONTEXT, pushInFontContext))
      return( 1);

   // the deepest legal push still works and unwinds
   ctx = makeContext( NVG_FULL_CONTEXT);
   if( ! ctx)
      return( failed( "could not create context"));
   nvgBeginFrame( ctx, NVG_TEST_WINDOW, NVG_TEST_WINDOW, 1.f);
   for( i = 0; i < NVG_MAX_FRAMES; i++)
      nvgPush( ctx, NVG_TEST_LAYER, NVG_TEST_LAYER, 1.f);
   for( i = 0; i < NVG_MAX_FRAMES; i++)
      nvgPop( ctx);
   nvgEndFrame( ctx);
   nvgDeleteInternal( ctx);

#endif

   printf( "%s\n", "ok");
   return( 0);
}
