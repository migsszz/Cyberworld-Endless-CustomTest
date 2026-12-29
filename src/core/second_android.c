/* second_android.h. The game draws the second screen into `pixels` and
 * turns them into Android's order; GameActivity.secondFrame then has Java's
 * main thread copy them into a Bitmap (SecondScreen.java), with LCD 3x over
 * it or not (platform_second_screen_look). The next picture waits for that
 * copy (nativeCopied), so none is drawn over while Java reads it, and no
 * picture allocates anything. */
#include "second_android.h"

#ifdef __ANDROID__
#include <jni.h>

#include <SDL.h>

#include "platform.h"
#include "platform_second.h"

static uint32_t pixels[SECOND_MAX_W * SECOND_MAX_H];
static SDL_atomic_t display;   /* the display's size from Java's thread, w << 16 | h; 0 none */
static SDL_atomic_t copying;   /* a picture handed to Java, not yet copied */
static SDL_atomic_t tapped;    /* a tap from Java's thread, 1 + (x << 16 | y); 0 none */
static SDL_atomic_t finger;    /* the finger down there, as a tap's */
static int drawn_w, drawn_h;
static bool dark = true;       /* what Java shows (or will, once its queue runs) is black */
static int said;               /* the display last logged */

/* GameActivity.secondFrame(w, h, lcd3x) for the picture drawn, or secondDark(),
 * on the game's thread (SDL's, with its own JNIEnv); false once Java lacks
 * them or one threw, after which neither is called again */
static bool tell_java(bool picture) {
	static jmethodID frame, blank;
	static bool missing;
	JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
	jobject activity = (jobject)SDL_AndroidGetActivity();
	if (!env || !activity || missing) {
		if (env && activity) (*env)->DeleteLocalRef(env, activity);
		return false;
	}
	if (!frame) {
		jclass cls = (*env)->GetObjectClass(env, activity);
		frame = (*env)->GetMethodID(env, cls, "secondFrame", "(IIZ)V");
		if (frame) blank = (*env)->GetMethodID(env, cls, "secondDark", "()V");
		(*env)->DeleteLocalRef(env, cls);
	}
	if (frame && blank) {
		bool lcd3x;
		(void)platform_second_screen_look(&lcd3x);
		if (picture) (*env)->CallVoidMethod(env, activity, frame, (jint)drawn_w, (jint)drawn_h, (jboolean)(lcd3x ? JNI_TRUE : JNI_FALSE));
		else (*env)->CallVoidMethod(env, activity, blank);
	}
	bool ok = frame && blank && !(*env)->ExceptionCheck(env);
	if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
	(*env)->DeleteLocalRef(env, activity);
	if (!ok) {
		missing = true;
		SDL_Log("second screen: GameActivity did not take its picture");
	}
	return ok;
}

uint32_t *second_android_begin(int *w, int *h) {
	int d = SDL_AtomicGet(&display);
	if (!d || SDL_AtomicGet(&copying)) return NULL;
	platform_second_fit(d >> 16, d & 0xFFFF, w, h);
	if (d != said) {
		said = d;
		SDL_Log("second screen %dx%d: the map drawn at %dx%d", d >> 16, d & 0xFFFF, *w, *h);
	}
	drawn_w = *w;
	drawn_h = *h;
	return pixels;
}

void second_android_end(bool on) {
	if (!on) {
		second_android_dark();
		return;
	}
#if SDL_BYTEORDER == SDL_LIL_ENDIAN
	/* (RGBA8888 keeps R in its top byte, the last in memory here; an
	 * Android bitmap's pixels are R, G, B, A in memory) */
	for (int i = 0, n = drawn_w * drawn_h; i < n; ++i) pixels[i] = SDL_Swap32(pixels[i]);
#endif
	SDL_AtomicSet(&copying, 1);
	if (tell_java(true)) dark = false;
	else SDL_AtomicSet(&copying, 0);
}

void second_android_dark(void) {
	if (dark) return;
	dark = true;
	tell_java(false);
}

bool second_android_there(void) { return SDL_AtomicGet(&display) != 0; }

/* the point Java packed as `t`, in the picture last drawn */
static bool unpack(int t, int *x, int *y, int *w, int *h) {
	if (!t || !drawn_w) return false;
	*x = (t - 1) >> 16;
	*y = (t - 1) & 0xFFFF;
	*w = drawn_w;
	*h = drawn_h;
	return true;
}

bool second_android_tap(int *x, int *y, int *w, int *h) { return unpack(SDL_AtomicSet(&tapped, 0), x, y, w, h); }
bool second_android_finger(int *x, int *y, int *w, int *h) { return unpack(SDL_AtomicGet(&finger), x, y, w, h); }

/* Java's side (SecondScreen's natives, but for LCD 3x's stripes, which are
 * lcd_second.c's), on its main thread. */
JNIEXPORT jobject JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativePixels(JNIEnv *env, jclass cls);
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeDisplay(JNIEnv *env, jclass cls, jint w, jint h);
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeCopied(JNIEnv *env, jclass cls);
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeTap(JNIEnv *env, jclass cls, jint x, jint y);
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeFinger(JNIEnv *env, jclass cls, jint x, jint y);

/* the pixels, which Java copies each picture from (the first w * h * 4
 * bytes), once */
JNIEXPORT jobject JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativePixels(JNIEnv *env, jclass cls) {
	return (*env)->NewDirectByteBuffer(env, pixels, (jlong)sizeof pixels);
}

/* the size of the display's picture (its view's), 0 x 0 once it is gone */
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeDisplay(JNIEnv *env, jclass cls, jint w, jint h) {
	SDL_AtomicSet(&display, w > 0 && h > 0 && w < 0x8000 && h < 0x10000 ? (int)(w << 16 | h) : 0);
	SDL_AtomicSet(&finger, 0);   /* (a view gone under it says nothing more of it) */
}

/* the last picture copied: the next may be drawn */
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeCopied(JNIEnv *env, jclass cls) {
	SDL_AtomicSet(&copying, 0);
}

static int packed(jint x, jint y) { return x >= 0 && y >= 0 && x < SECOND_MAX_W && y < SECOND_MAX_H ? 1 + (int)(x << 16 | y) : 0; }

/* a finger let go on the display's picture, at its pixel (x, y) */
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeTap(JNIEnv *env, jclass cls, jint x, jint y) {
	if (packed(x, y)) SDL_AtomicSet(&tapped, packed(x, y));
}

/* the finger down there now; off the picture, or lifted (-1, -1), none */
JNIEXPORT void JNICALL Java_io_github_saschb2b_cyberworldendless_SecondScreen_nativeFinger(JNIEnv *env, jclass cls, jint x, jint y) {
	SDL_AtomicSet(&finger, packed(x, y));
}
#endif
