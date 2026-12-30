#ifndef FIRESTAFF_CSB_V22_GL_API_H
#define FIRESTAFF_CSB_V22_GL_API_H

/* OpenGL 3.3 core entry points for the CSB Modern renderer.
 *
 * Windows exports only OpenGL 1.1 from opengl32.dll, and Apple's headers and
 * framework stop at a different version than Linux. SDL supplies the types
 * and the addresses on all three, so one source file serves every platform.
 *
 * Include this header instead of <GL/gl.h>, and before csb_v22_gpu_timer.h.
 * Call csb_v22_gl_api_load() with a current context before the first call. */
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>

#ifdef __cplusplus
extern "C" {
#endif

/* X(return type, name without the gl prefix, parameters) */
#define CSB_V22_GL_FUNCTIONS(X) \
    X(void, ActiveTexture, (GLenum texture)) \
    X(void, AttachShader, (GLuint program, GLuint shader)) \
    X(void, BeginQuery, (GLenum target, GLuint id)) \
    X(void, BindBuffer, (GLenum target, GLuint buffer)) \
    X(void, BindBufferBase, (GLenum target, GLuint index, GLuint buffer)) \
    X(void, BindBufferRange, (GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size)) \
    X(void, BindFragDataLocation, (GLuint program, GLuint color, const GLchar *name)) \
    X(void, BindFramebuffer, (GLenum target, GLuint framebuffer)) \
    X(void, BindSampler, (GLuint unit, GLuint sampler)) \
    X(void, BindTexture, (GLenum target, GLuint texture)) \
    X(void, BindVertexArray, (GLuint array)) \
    X(void, BlendFuncSeparate, (GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha)) \
    X(void, BufferData, (GLenum target, GLsizeiptr size, const void *data, GLenum usage)) \
    X(void, BufferSubData, (GLenum target, GLintptr offset, GLsizeiptr size, const void *data)) \
    X(GLenum, CheckFramebufferStatus, (GLenum target)) \
    X(void, Clear, (GLbitfield mask)) \
    X(void, ClearBufferfv, (GLenum buffer, GLint drawbuffer, const GLfloat *value)) \
    X(void, ClearColor, (GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha)) \
    X(void, ClearDepth, (GLclampd depth)) \
    X(void, ColorMask, (GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha)) \
    X(void, ColorMaski, (GLuint index, GLboolean r, GLboolean g, GLboolean b, GLboolean a)) \
    X(void, CompileShader, (GLuint shader)) \
    X(GLuint, CreateProgram, (void)) \
    X(GLuint, CreateShader, (GLenum type)) \
    X(void, CullFace, (GLenum mode)) \
    X(void, DeleteBuffers, (GLsizei n, const GLuint *buffers)) \
    X(void, DeleteFramebuffers, (GLsizei n, const GLuint *framebuffers)) \
    X(void, DeleteProgram, (GLuint program)) \
    X(void, DeleteQueries, (GLsizei n, const GLuint *ids)) \
    X(void, DeleteSamplers, (GLsizei count, const GLuint *samplers)) \
    X(void, DeleteShader, (GLuint shader)) \
    X(void, DeleteSync, (GLsync sync)) \
    X(void, DeleteTextures, (GLsizei n, const GLuint *textures)) \
    X(void, DeleteVertexArrays, (GLsizei n, const GLuint *arrays)) \
    X(void, DepthFunc, (GLenum func)) \
    X(void, DepthMask, (GLboolean flag)) \
    X(void, DepthRange, (GLclampd near_val, GLclampd far_val)) \
    X(void, Disable, (GLenum cap)) \
    X(void, DisableVertexAttribArray, (GLuint index)) \
    X(void, Disablei, (GLenum target, GLuint index)) \
    X(void, DrawArrays, (GLenum mode, GLint first, GLsizei count)) \
    X(void, DrawBuffer, (GLenum mode)) \
    X(void, DrawBuffers, (GLsizei n, const GLenum *bufs)) \
    X(void, DrawElements, (GLenum mode, GLsizei count, GLenum type, const GLvoid *indices)) \
    X(void, Enable, (GLenum cap)) \
    X(void, EnableVertexAttribArray, (GLuint index)) \
    X(void, Enablei, (GLenum target, GLuint index)) \
    X(void, EndQuery, (GLenum target)) \
    X(GLsync, FenceSync, (GLenum condition, GLbitfield flags)) \
    X(void, Flush, (void)) \
    X(void, FramebufferTexture2D, (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
    X(void, FramebufferTextureLayer, (GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer)) \
    X(void, FrontFace, (GLenum mode)) \
    X(void, GenBuffers, (GLsizei n, GLuint *buffers)) \
    X(void, GenFramebuffers, (GLsizei n, GLuint *framebuffers)) \
    X(void, GenQueries, (GLsizei n, GLuint *ids)) \
    X(void, GenSamplers, (GLsizei count, GLuint *samplers)) \
    X(void, GenTextures, (GLsizei n, GLuint *textures)) \
    X(void, GenVertexArrays, (GLsizei n, GLuint *arrays)) \
    X(void, GenerateMipmap, (GLenum target)) \
    X(void, GetActiveUniformBlockiv, (GLuint program, GLuint uniformBlockIndex, GLenum pname, GLint *params)) \
    X(void, GetBooleani_v, (GLenum target, GLuint index, GLboolean *data)) \
    X(void, GetBooleanv, (GLenum pname, GLboolean *params)) \
    X(void, GetDoublev, (GLenum pname, GLdouble *params)) \
    X(GLenum, GetError, (void)) \
    X(void, GetFloatv, (GLenum pname, GLfloat *params)) \
    X(void, GetInteger64i_v, (GLenum target, GLuint index, GLint64 *data)) \
    X(void, GetIntegeri_v, (GLenum target, GLuint index, GLint *data)) \
    X(void, GetIntegerv, (GLenum pname, GLint *params)) \
    X(void, GetProgramInfoLog, (GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog)) \
    X(void, GetProgramiv, (GLuint program, GLenum pname, GLint *params)) \
    X(void, GetQueryObjectiv, (GLuint id, GLenum pname, GLint *params)) \
    X(void, GetQueryObjectui64v, (GLuint id, GLenum pname, GLuint64 *params)) \
    X(void, GetQueryiv, (GLenum target, GLenum pname, GLint *params)) \
    X(void, GetShaderInfoLog, (GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog)) \
    X(void, GetShaderiv, (GLuint shader, GLenum pname, GLint *params)) \
    X(const GLubyte *, GetString, (GLenum name)) \
    X(const GLubyte *, GetStringi, (GLenum name, GLuint index)) \
    X(void, GetTexImage, (GLenum target, GLint level, GLenum format, GLenum type, GLvoid *pixels)) \
    X(void, GetTexLevelParameteriv, (GLenum target, GLint level, GLenum pname, GLint *params)) \
    X(GLuint, GetUniformBlockIndex, (GLuint program, const GLchar *uniformBlockName)) \
    X(GLint, GetUniformLocation, (GLuint program, const GLchar *name)) \
    X(GLboolean, IsEnabled, (GLenum cap)) \
    X(GLboolean, IsEnabledi, (GLenum target, GLuint index)) \
    X(GLboolean, IsSync, (GLsync sync)) \
    X(GLboolean, IsTexture, (GLuint texture)) \
    X(void, LinkProgram, (GLuint program)) \
    X(void, PixelStorei, (GLenum pname, GLint param)) \
    X(void, PolygonMode, (GLenum face, GLenum mode)) \
    X(void, PolygonOffset, (GLfloat factor, GLfloat units)) \
    X(void, ReadPixels, (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels)) \
    X(void, SamplerParameteri, (GLuint sampler, GLenum pname, GLint param)) \
    X(void, ShaderSource, (GLuint shader, GLsizei count, const GLchar *const*string, const GLint *length)) \
    X(void, TexImage2D, (GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *pixels)) \
    X(void, TexImage3D, (GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const GLvoid *pixels)) \
    X(void, TexParameterf, (GLenum target, GLenum pname, GLfloat param)) \
    X(void, TexParameteri, (GLenum target, GLenum pname, GLint param)) \
    X(void, TexSubImage2D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels)) \
    X(void, TexSubImage3D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const GLvoid *pixels)) \
    X(void, Uniform1f, (GLint location, GLfloat v0)) \
    X(void, Uniform1fv, (GLint location, GLsizei count, const GLfloat *value)) \
    X(void, Uniform1i, (GLint location, GLint v0)) \
    X(void, Uniform1ui, (GLint location, GLuint v0)) \
    X(void, Uniform2f, (GLint location, GLfloat v0, GLfloat v1)) \
    X(void, Uniform2fv, (GLint location, GLsizei count, const GLfloat *value)) \
    X(void, Uniform3f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2)) \
    X(void, Uniform3fv, (GLint location, GLsizei count, const GLfloat *value)) \
    X(void, Uniform4f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)) \
    X(void, Uniform4fv, (GLint location, GLsizei count, const GLfloat *value)) \
    X(void, Uniform4uiv, (GLint location, GLsizei count, const GLuint *value)) \
    X(void, UniformBlockBinding, (GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding)) \
    X(void, UniformMatrix4fv, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value)) \
    X(void, UseProgram, (GLuint program)) \
    X(void, VertexAttribPointer, (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer)) \
    X(void, Viewport, (GLint x, GLint y, GLsizei width, GLsizei height)) \
    X(void, WaitSync, (GLsync sync, GLbitfield flags, GLuint64 timeout))

typedef struct CSB_V22_GLApi {
#define CSB_V22_GL_MEMBER(type, name, parameters) \
    type (APIENTRY *name) parameters;
    CSB_V22_GL_FUNCTIONS(CSB_V22_GL_MEMBER)
#undef CSB_V22_GL_MEMBER
} CSB_V22_GLApi;

extern CSB_V22_GLApi csb_v22_gl;

/* Look up every entry point through the current context. Return zero, and
 * leave the table empty, unless all of them exist. Later calls are free. */
int csb_v22_gl_api_load(void);

#ifdef __cplusplus
}
#endif

#undef glActiveTexture
#define glActiveTexture csb_v22_gl.ActiveTexture
#undef glAttachShader
#define glAttachShader csb_v22_gl.AttachShader
#undef glBeginQuery
#define glBeginQuery csb_v22_gl.BeginQuery
#undef glBindBuffer
#define glBindBuffer csb_v22_gl.BindBuffer
#undef glBindBufferBase
#define glBindBufferBase csb_v22_gl.BindBufferBase
#undef glBindBufferRange
#define glBindBufferRange csb_v22_gl.BindBufferRange
#undef glBindFragDataLocation
#define glBindFragDataLocation csb_v22_gl.BindFragDataLocation
#undef glBindFramebuffer
#define glBindFramebuffer csb_v22_gl.BindFramebuffer
#undef glBindSampler
#define glBindSampler csb_v22_gl.BindSampler
#undef glBindTexture
#define glBindTexture csb_v22_gl.BindTexture
#undef glBindVertexArray
#define glBindVertexArray csb_v22_gl.BindVertexArray
#undef glBlendFuncSeparate
#define glBlendFuncSeparate csb_v22_gl.BlendFuncSeparate
#undef glBufferData
#define glBufferData csb_v22_gl.BufferData
#undef glBufferSubData
#define glBufferSubData csb_v22_gl.BufferSubData
#undef glCheckFramebufferStatus
#define glCheckFramebufferStatus csb_v22_gl.CheckFramebufferStatus
#undef glClear
#define glClear csb_v22_gl.Clear
#undef glClearBufferfv
#define glClearBufferfv csb_v22_gl.ClearBufferfv
#undef glClearColor
#define glClearColor csb_v22_gl.ClearColor
#undef glClearDepth
#define glClearDepth csb_v22_gl.ClearDepth
#undef glColorMask
#define glColorMask csb_v22_gl.ColorMask
#undef glColorMaski
#define glColorMaski csb_v22_gl.ColorMaski
#undef glCompileShader
#define glCompileShader csb_v22_gl.CompileShader
#undef glCreateProgram
#define glCreateProgram csb_v22_gl.CreateProgram
#undef glCreateShader
#define glCreateShader csb_v22_gl.CreateShader
#undef glCullFace
#define glCullFace csb_v22_gl.CullFace
#undef glDeleteBuffers
#define glDeleteBuffers csb_v22_gl.DeleteBuffers
#undef glDeleteFramebuffers
#define glDeleteFramebuffers csb_v22_gl.DeleteFramebuffers
#undef glDeleteProgram
#define glDeleteProgram csb_v22_gl.DeleteProgram
#undef glDeleteQueries
#define glDeleteQueries csb_v22_gl.DeleteQueries
#undef glDeleteSamplers
#define glDeleteSamplers csb_v22_gl.DeleteSamplers
#undef glDeleteShader
#define glDeleteShader csb_v22_gl.DeleteShader
#undef glDeleteSync
#define glDeleteSync csb_v22_gl.DeleteSync
#undef glDeleteTextures
#define glDeleteTextures csb_v22_gl.DeleteTextures
#undef glDeleteVertexArrays
#define glDeleteVertexArrays csb_v22_gl.DeleteVertexArrays
#undef glDepthFunc
#define glDepthFunc csb_v22_gl.DepthFunc
#undef glDepthMask
#define glDepthMask csb_v22_gl.DepthMask
#undef glDepthRange
#define glDepthRange csb_v22_gl.DepthRange
#undef glDisable
#define glDisable csb_v22_gl.Disable
#undef glDisableVertexAttribArray
#define glDisableVertexAttribArray csb_v22_gl.DisableVertexAttribArray
#undef glDisablei
#define glDisablei csb_v22_gl.Disablei
#undef glDrawArrays
#define glDrawArrays csb_v22_gl.DrawArrays
#undef glDrawBuffer
#define glDrawBuffer csb_v22_gl.DrawBuffer
#undef glDrawBuffers
#define glDrawBuffers csb_v22_gl.DrawBuffers
#undef glDrawElements
#define glDrawElements csb_v22_gl.DrawElements
#undef glEnable
#define glEnable csb_v22_gl.Enable
#undef glEnableVertexAttribArray
#define glEnableVertexAttribArray csb_v22_gl.EnableVertexAttribArray
#undef glEnablei
#define glEnablei csb_v22_gl.Enablei
#undef glEndQuery
#define glEndQuery csb_v22_gl.EndQuery
#undef glFenceSync
#define glFenceSync csb_v22_gl.FenceSync
#undef glFlush
#define glFlush csb_v22_gl.Flush
#undef glFramebufferTexture2D
#define glFramebufferTexture2D csb_v22_gl.FramebufferTexture2D
#undef glFramebufferTextureLayer
#define glFramebufferTextureLayer csb_v22_gl.FramebufferTextureLayer
#undef glFrontFace
#define glFrontFace csb_v22_gl.FrontFace
#undef glGenBuffers
#define glGenBuffers csb_v22_gl.GenBuffers
#undef glGenFramebuffers
#define glGenFramebuffers csb_v22_gl.GenFramebuffers
#undef glGenQueries
#define glGenQueries csb_v22_gl.GenQueries
#undef glGenSamplers
#define glGenSamplers csb_v22_gl.GenSamplers
#undef glGenTextures
#define glGenTextures csb_v22_gl.GenTextures
#undef glGenVertexArrays
#define glGenVertexArrays csb_v22_gl.GenVertexArrays
#undef glGenerateMipmap
#define glGenerateMipmap csb_v22_gl.GenerateMipmap
#undef glGetActiveUniformBlockiv
#define glGetActiveUniformBlockiv csb_v22_gl.GetActiveUniformBlockiv
#undef glGetBooleani_v
#define glGetBooleani_v csb_v22_gl.GetBooleani_v
#undef glGetBooleanv
#define glGetBooleanv csb_v22_gl.GetBooleanv
#undef glGetDoublev
#define glGetDoublev csb_v22_gl.GetDoublev
#undef glGetError
#define glGetError csb_v22_gl.GetError
#undef glGetFloatv
#define glGetFloatv csb_v22_gl.GetFloatv
#undef glGetInteger64i_v
#define glGetInteger64i_v csb_v22_gl.GetInteger64i_v
#undef glGetIntegeri_v
#define glGetIntegeri_v csb_v22_gl.GetIntegeri_v
#undef glGetIntegerv
#define glGetIntegerv csb_v22_gl.GetIntegerv
#undef glGetProgramInfoLog
#define glGetProgramInfoLog csb_v22_gl.GetProgramInfoLog
#undef glGetProgramiv
#define glGetProgramiv csb_v22_gl.GetProgramiv
#undef glGetQueryObjectiv
#define glGetQueryObjectiv csb_v22_gl.GetQueryObjectiv
#undef glGetQueryObjectui64v
#define glGetQueryObjectui64v csb_v22_gl.GetQueryObjectui64v
#undef glGetQueryiv
#define glGetQueryiv csb_v22_gl.GetQueryiv
#undef glGetShaderInfoLog
#define glGetShaderInfoLog csb_v22_gl.GetShaderInfoLog
#undef glGetShaderiv
#define glGetShaderiv csb_v22_gl.GetShaderiv
#undef glGetString
#define glGetString csb_v22_gl.GetString
#undef glGetStringi
#define glGetStringi csb_v22_gl.GetStringi
#undef glGetTexImage
#define glGetTexImage csb_v22_gl.GetTexImage
#undef glGetTexLevelParameteriv
#define glGetTexLevelParameteriv csb_v22_gl.GetTexLevelParameteriv
#undef glGetUniformBlockIndex
#define glGetUniformBlockIndex csb_v22_gl.GetUniformBlockIndex
#undef glGetUniformLocation
#define glGetUniformLocation csb_v22_gl.GetUniformLocation
#undef glIsEnabled
#define glIsEnabled csb_v22_gl.IsEnabled
#undef glIsEnabledi
#define glIsEnabledi csb_v22_gl.IsEnabledi
#undef glIsSync
#define glIsSync csb_v22_gl.IsSync
#undef glIsTexture
#define glIsTexture csb_v22_gl.IsTexture
#undef glLinkProgram
#define glLinkProgram csb_v22_gl.LinkProgram
#undef glPixelStorei
#define glPixelStorei csb_v22_gl.PixelStorei
#undef glPolygonMode
#define glPolygonMode csb_v22_gl.PolygonMode
#undef glPolygonOffset
#define glPolygonOffset csb_v22_gl.PolygonOffset
#undef glReadPixels
#define glReadPixels csb_v22_gl.ReadPixels
#undef glSamplerParameteri
#define glSamplerParameteri csb_v22_gl.SamplerParameteri
#undef glShaderSource
#define glShaderSource csb_v22_gl.ShaderSource
#undef glTexImage2D
#define glTexImage2D csb_v22_gl.TexImage2D
#undef glTexImage3D
#define glTexImage3D csb_v22_gl.TexImage3D
#undef glTexParameterf
#define glTexParameterf csb_v22_gl.TexParameterf
#undef glTexParameteri
#define glTexParameteri csb_v22_gl.TexParameteri
#undef glTexSubImage2D
#define glTexSubImage2D csb_v22_gl.TexSubImage2D
#undef glTexSubImage3D
#define glTexSubImage3D csb_v22_gl.TexSubImage3D
#undef glUniform1f
#define glUniform1f csb_v22_gl.Uniform1f
#undef glUniform1fv
#define glUniform1fv csb_v22_gl.Uniform1fv
#undef glUniform1i
#define glUniform1i csb_v22_gl.Uniform1i
#undef glUniform1ui
#define glUniform1ui csb_v22_gl.Uniform1ui
#undef glUniform2f
#define glUniform2f csb_v22_gl.Uniform2f
#undef glUniform2fv
#define glUniform2fv csb_v22_gl.Uniform2fv
#undef glUniform3f
#define glUniform3f csb_v22_gl.Uniform3f
#undef glUniform3fv
#define glUniform3fv csb_v22_gl.Uniform3fv
#undef glUniform4f
#define glUniform4f csb_v22_gl.Uniform4f
#undef glUniform4fv
#define glUniform4fv csb_v22_gl.Uniform4fv
#undef glUniform4uiv
#define glUniform4uiv csb_v22_gl.Uniform4uiv
#undef glUniformBlockBinding
#define glUniformBlockBinding csb_v22_gl.UniformBlockBinding
#undef glUniformMatrix4fv
#define glUniformMatrix4fv csb_v22_gl.UniformMatrix4fv
#undef glUseProgram
#define glUseProgram csb_v22_gl.UseProgram
#undef glVertexAttribPointer
#define glVertexAttribPointer csb_v22_gl.VertexAttribPointer
#undef glViewport
#define glViewport csb_v22_gl.Viewport
#undef glWaitSync
#define glWaitSync csb_v22_gl.WaitSync

#endif
