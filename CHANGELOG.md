
***************************************************

With development spanning across several years, some changes, fixes, and features may exist that are documented insufficiently, or not documented at all. If you wish to see the implementation of the new features below, check out my project: [Amnesia: The Dark Descent - Remastered 2.0](https://www.amnesia.justletmedie.com).

***************************************************

Due to the length of this document, find the [table of contents](#table-of-contents) at the bottom of this file.

***************************************************
# Variable Timestep
**Keyword(s):** Performance, Physics, Engine

## Impact
* Players with capable hardware can play the game at FPS higher than 60.

## Info
Replaced fixed timestep logic with frame-time-based updates. A maximum timestep value prevents extreme simulation jumps at the expense of slowdown relative to real time.

Inferior to decoupled logic updates and rendering. Physics are not 1:1 with vanilla and several implementations required workarounds, patches, and some complete rewrites to become framerate independent.

***************************************************
# Shadow Softness
**Keyword(s):** Rendering, Performance, Modding, Engine, Editors, Game

## Impact
* Modders can choose rendered shadow blur amount per shadow-casting light.
* Modders can choose rendered shadow blur amount **and** shadow resolution per shadow-casting lamp entities.

## Info
The engine forwards a blur amount value into the light shader that controls how blurry a shadow should appear. The exact blur amounts are hardcoded and chosen based on the new ```eShadowMapBlurAmount``` enum but also automatically scaled with shadow resolution.  

Optimized shadow blur rendering by calculating a blur amount multiplier factor—and sending it to the light shader—using the camera's position, the shadow-casting light's position, and its radius to stop unnecessary shader work for lights deemed unimportant.

The level editor was given a _Shadow Softness_ drop-down list to spot light types and lamp entities mapped to the engine's ```None```, ```Low```, ```Medium```, ```High```, and ```Ultra``` blur amount levels.  

The game reads ```ShadowSoftness``` enums for lamp entities and applies those settings to child spot light types. The editor was patched to read ```AffectOwnShadowBlur``` to 
visualize changing the blur size in real time.
***************************************************
# Expanded the SSAO Shader
**Keyword(s):** Rendering, Engine

## Impact
* Visual improvements for screen space ambient occlusion.

## Info
The engine defines new variables for the SSAO shader.  

* The new ```RangeCheck``` preprocessor allows compilation of an SSAO shader variant that removes unwanted occlusion on distant surfaces. 
* ```DepthDiffThreshold``` defines the maximum distance between two objects where occlusion is still allowed. 
* ```DepthTransition``` controls the smoothness of the transition from occuled to not occuled. 
* ```SSAOExp``` controls occlusion contrast. 
* ```SSAOIntensity``` controls the final strength of the occlusion effect. 
* Removed ```SSAOBufferSizeDiv``` as the resolution divisor is now consistent with a linear depth buffer divisor spanning the renderer class.
* Removed ```SSAOType```: the shader is always applied directly to the color buffer.

***************************************************
# Rewrote the Bloom Post Effect Shader
**Keyword(s):** Rendering, Engine

## Impact
* Produces smoother and wider glow.
* Improved highlight isolation.
* Provides greater control over the final effect.
* More consistent glow width across different resolutions.

## Info
Bloom is now HDR compatible, using RGBA16F pixel format instead of the former standard RGBA buffers.  

### Referenced files
* <u>posteffect_bloom_threshold_frag.glsl</u>: extracts bright areas from the image before blurring.
* <u>posteffect_gaussian_blur_frag.glsl</u>: a reusable alternative, across the engine and game, to the dedicated bloom blur shader. A special ```BloomBlur``` preprocessor still allows bloom-specific behavior.
* <u>posteffect_bloom_downscale_frag.glsl</u>: downscales bloom textures ```glBloomMipLevels``` amount of times.
* <u>posteffect_bloom_frag.glsl</u>: to sample multiple bloom textures (as opposed to just one). ```afBloomStrength``` controls the general strength of the bloom effect, while ```afBloomSaturation``` controls the saturation.

***************************************************
# Expanded the Color Conversion Post Effect & Added Color Balance
**Keyword(s):** Rendering, Modding, Engine, Editors

## Impact
* More visually pleasant sepia effect.
* Modders can apply global color-balance globally per map or dynamically through scripting.

## Info

The edited color conversion post effect now allows two new modes, three in total:
* **Colored**: standard color grading.
* **Monochromatic**: (new) gradient-map effect.
* **Preserve luma**: (new) color-balance effect.

The in-game sepia effect was switched to use the _monochromatic mode_.  

HPL maps now support a _color balance_ effect that can be configured through the level editor's _level settings window_ under _color balance_. Additionally, a new script function ```FadeColorBalance(..)``` allows modders to dynamically, during gameplay, change, fade in, fade out, and increase or decrease the color balance strength to give their maps or specific map sections unique visuals.

* The level editor is not capable of previewing color balance, only setting it up globally.
* The 1D texture is copied to memory and updates to it require full game restarts to be reflected in-game.

***************************************************
# Color Grade Post Effect Shader
**Keyword(s):** Rendering, Engine

## Impact
* Adds shader-based gamma correction that fixes some shortcomings of the old SLD2 implementation, such as:
  * No longer affects the actual monitor/desktop gamma (sometimes resulted in the monitor getting stuck at the game's gamma setting).
  * More consistent compatibility across display modes.
  * Control over the gamma curve shape.
  * Less visible banding.
* New _Vibrance_ effect boosts low-saturation pixels, keeping well saturated pixels untouched.
* _Darkness desaturation_ effect lowers saturation in darker pixels mimicking loss of information in darkness.

## Info
The newly referenced <u>posteffect_composite_frag.glsl</u> shader file is forwarded uniform bool variables intended to switch on/off sections of the shader without having to recompile it (without having to restart the game).

To take advantage of the shader-based gamma, the game must always create and run this shader. The shader requires the Low Level Graphics class to disable the standard gamma correction by setting ```mbUseGammaCorrection``` to ```false```, otherwise the engine sets the uniform bool variable ```abGamma``` to ```false```.

***************************************************
# FXAA Post Effect Shader
**Keyword(s):** Rendering, Architecture, Engine

## Impact
* More modular and potentially faster anti-aliasing approach with comparable or better visual results relative to the original _Edge Smooth_ implementation.

## Info
Anti-aliasing shader is now an independent Post Effect referencing a <u>posteffect_fxaa_frag.glsl</u> shader file. This makes it easier to edit, disable, enable, or re-order using the existing Post Effect Composite chain. Since it no longer lives tightly coupled inside the deferred renderer, it can also handle sharp edges generated by other post effect shaders (depending on the game post effect creation order/priority).  

The shader no longer does any depth-unpacking work and handles anti-aliasing without sampling the depth and normal buffers. The old implementation performs approx. 19 texture lookups, now only about 6.

```afEdgeThresholdMin``` controls the minimum required pixel brightness difference for edge detection. ```afEdgeThreshold``` controls edge detection based on surrounding pixels. ```afSubpixelQuality``` defines how strongly the shader smooths high-frequency pixel variations. ```alSearchSteps``` tells the shader how far to continue a search along a detected edge.

***************************************************
# Gaussian Blur Post Effect Shader
**Keyword(s):** Rendering, Architecture, Engine

## Impact
* The engine now provides a reusable texture-blurring shader.

## Info
References the <u>posteffect_gaussian_blur_frag.glsl</u> shader file. It was created with the intention of having a general texture-blurring output instead of duplicated per-shader specific blur.  

The game was patched to create the shader for user-interface blur effects. The new bloom post effect shader makes use of it with its own compiled variant using the ```BloomBlur``` preprocessor.

***************************************************
# Expanded the ImageTrail Post Effect Shader
**Keyword(s):** Rendering, Engine

## Impact
* More visually pleasing motion blur effect.
* More consistent visuals across different framerates.
* Less banding via an accumulation texture format upgrade.

## Info
The new ```afCenterAmount```, ```afCenterRadius```, and ```afCenterFeather``` uniform variables add means to control the strength of the effect at the screen's center. With the right configuration, this allows the center of the screen to be smeared to a lesser extent, keeping the edges unaffected.  

***************************************************
# Lens Distortion Post Effect Shader
**Keyword(s):** Rendering, Engine

## Impact
* Added *Chromatic aberration*: shifts RGB channels at the screen edges.
* Added *Barrel distortion*: pinches the screen inward.
* Added *Vignette* smoothly: darkens the image at its edges.

## Info
References <u>posteffect_lens_distortion_frag.glsl</u>. Uniform bools ```abBarrelDistortion```, ```abChromaticAberration```, and ```abVignette``` allow the shader to toggle individual lens distortion effects at runtime with no requirement to recompile the shader (and restart the game).

***************************************************
# Sharpen Post Effect Shader.
**Keyword(s):** Rendering, Engine

## Impact
* Sharpens the screen image based on a desired sharpness value.

## Info
References <u>posteffect_sharpen_frag.glsl</u>.

***************************************************
# sRGB Rendering Pipeline
**Keyword(s):** Rendering, Architecture, Engine

## Impact
* The engine can now switch to a Standard RGB rendering pipeline.
* For the average user, there is no visual impact (disabled by default).

## Info
The Low Level Graphics bool ```mbStandardRGBPipeline``` enables or disables this feature. The feature is disabled by default for art-direction purposes. This feature is mostly untested and remains experimental.

The engine can distinguish between color textures and data maps and request sRGB texture loading for color textures. Cached texture conflicts issue a warning an attempt a reload.

Textures mark themselves for sRGB using ```SetLoadAsStandardRGB(..)``` to allow OpenGL to choose the appropriate storage format. Compressed DXT textures receive corresponding sRGB internal formats and floating-point textures are excluded. Once a texture with such format is sampled, OpenGL automatically converts its RGB components into linear values.

Framebuffers can report the encoding of their color attachments using ```GetColorEncoding()``` using the new ```eFrameBufferColorEncoding``` enum.

A new sRGB encode post effect shader that references the file <u>posteffect_srgb_encode_frag.glsl</u> handles the final conversion from linear RGB to sRGB. 
* The engine can request this shader to tone map if not done already.
* If framebuffer sRGB conversion is supported and the destination is sRGB capable, encoding is done by OpenGL. Otherwise the engine requests the shader to do it manually.

***************************************************
# High Dynamic Range (HDR) Rendering
**Keyword(s):** Rendering, Modding, Engine, Editors

## Impact
* Lighting information is no longer discarded when it reaches values above ```1.0```.
* Added a tone mapping shader.
* Added automatic exposure control (eye adaptation).
* Expanded the editors' [color picker](#updated-color-picker) to allow HDR values.
* Added ```EmissionStrength``` variable for ```Illumination``` Texture Units.
* Added ```EnvMapStrength``` variable for ```CubeMap``` Texture Units.

## Info
The engine was patched to render the scene into a RGBA16F floating-point texture preserving HDR values where they appear.

### Tone mapping & exposure
The engine references a shader file <u>posteffect_luma_frag.glsl</u> that downscales the image texture to measure the average screen luminance (brightness). The calculated average screen brightness is used in the <u>posteffect_exposure_adapt_frag.glsl</u> shader to automatically increase or decrease exposure over time by alternating between two 1x1 textures. Lastly, the referenced <u>posteffect_tonemap_frag.glsl</u> tone maps the final image from HDR into displayable values.  

### Color picker 
The [color picker](#updated-color-picker) now handles HDR values. As opposed to specific contextual intensity sliders, this implementation allows choosing HDR values for almost anything from Particle Systems, Billboards, Fog, to Skyboxes and Lights.

### Illumination and cubemap textures  
Using the ```EmissionStrength``` variable for ```soliddiffuse``` material with assigned ```Illumination``` texture unit, or ```EnvMapStrength``` for materials with assigned ```CubeMap``` texture unit, modders can control the illumination amount of either the illumination texture or the cube map texture.  
* Values below ```1.0``` decrease the brightness. This allows using the full available range of the texture, and avoid banding on the texture, without worrying about its final brightness.
* Values above ```1.0``` can push the texture into the HDR range, benefiting from tone mapping (and potentially from auto-exposure), without having to support and manage large floating-point texture formats.

***************************************************
# Soft Box Light Edges
**Keyword(s):** Game, Rendering, Modding

## Impact
* Modders can hide hard edges at box lights' bounds.
* Visually pleasing box light boundaries.

## Info
A new variable ```FadeDistance``` defines the span of the fade from no light influence to full light influence in normalized distance relative to the box light's size, 
* i.e. ```0.25``` = 25% of box light's size.

|Fade Distance: |0.1|0.5|1.0|
|-|-|-|-|
| Real Fade Distance   | 1/10 of the box light's size | half of the box light's size         | full span of the box light |

***************************************************
# Water Depth Sampling
**Keyword(s):** Engine, Rendering, Modding

## Impact
* Several new material variables for water allow modders to customize how it looks and reacts to the environment.

## Info
The water material now samples the linear depth texture provided by the renderer assuming [the feature is enabled](#transparency-quality) (unavailable for editors).

### Fading
As the water plane comes in contact with the environment it no longer needs to harshly cut-off and subtly fade instead. Modders can use the following variables to tune the effect:  
```ContactDecreaseReflWidth```, ```ContactDecreaseReflBoost```, ```EdgeFadeWidth```, ```EdgeFadePow```.

### Foam
At the point where the water plane is touching surrounding geometry, the shader can now render subtle foam. Modders can tune the effect using:  
```ContactWidth```, ```ContactEdgeFadePow```, ```FoamWaveStrength```, ```FoamStrength```.

***************************************************
# Lights Affect Transparent Objects
**Keyword(s):** Engine, Rendering, Modding

## Impact
* Transparent objects properly react to the lights.
* Modders can specify what transparent materials are affected and how.
* Modders are able to individually disable the effect per particle system down to individual particles.

## Info
The orignal materials did already feature an ```AffectedByLights``` variable for materials, however, this merely changed how _transparent_ the transparent material was based on its _incorrectly calculated light level_.  

The feature was expanded to calculate the exact final RGB color at the object's 3D world position to be forwarded into the <u>deferred_transparent_frag.glsl</u> shader file.  
* Falloff maps (even custom textures) are properly taken into account for both spot and point light types;
* same for _spot falloff_ maps exclusive to spot light types;
* and even the new [box light fade](#soft-box-light-edges) feature.

Renderer setting is authorative: the player must have the [feature enabled in their options](#transparency-quality).  
Only transparent materials with ```AffectedByLights``` set to ```true``` in the material editor will use this feature.  
If the material is to be used in a particle system, individual particles must have ```Disable Affected by Lights``` set to ```false```.  
Lastly, when it comes to particle systems, individual particle systems in the map also received their own ```Disable Affected by Lights``` toggle.

Should the effect prove too strong—especially for weak textures such as fog, dust, or water—a new material variable ```LimitLightInfluence``` limits the influence lights have over the texture.

### Notes
Transparent object affected by lights..
* ..no longer combine. This ensures each object can calculate the light influence independently but can worsen performance compared to standard static objects.  
* ..do not update their light level every frame and the final color is interpolated between frames to save on performance.
* ..are shuffled based on their ID's to avoid synchronized updates in turn preventing lag spikes.

***************************************************
# Soft Transparent Objects
**Keyword(s):** Engine, Rendering, Modding

## Impact
* Transparent materials, such as fog or dust, will no longer harshly clip through geometry when touching it.

## Info
The new material variable ```ContactFadeAmount``` defines the '_softness_' of the transparent material. Higher number results in a softer fade at the contact point. When this feature is [enabled](#transparency-quality) (unavailable for editors), the <u>deferred_transparent_frag.glsl</u> samples the linear depth texture provided by the renderer.

***************************************************
# Transparent Shadow Casters
**Keyword(s):** Engine, Rendering, Modding

## Impact
* Transparent objects can now cast shadows.

## Info
A new variable for transparent materials, ```CastsShadows```, allows transparent objects to cast shadows. This allows the _geometry_, the transparent material is assigned to, to cast shadows.  

Mostly usable for objects which geometry also defines it's outline, such as bottles, glasses, curtains, etc.; the shader does _not_ calculate the material's 'transparency' for the final shadow.

***************************************************
# Deferred Skybox
**Keyword(s):** Rendering, Engine

## Impact
* Skybox can be pushed into [HDR range](#high-dynamic-range-hdr-rendering).

## Notes
Generally, this provides no functional or visual change. However, modders can now set the skybox color to anything, even [beyond ```1.0``` brightness](#color-picker), potentially pushing it into the [HDR range](#high-dynamic-range-hdr-rendering) benefiting from [tone mapping and auto-exposure](#tone-mapping--exposure).

The ```cWorld``` class no longer updates vertex buffer data every time the skybox color changes. It instead writes into a member float variable which gets passed into the <u>deferred_skybox_frag.glsl</u> shader file.

***************************************************
# Extended Fog Shader
**Keyword(s):** Rendering, Engine

## Impact
* Less banding in fog.

## Info
Engine now produces new uniforms and one texture bind for low and high frequency noise for the <u>deferred_fog_frag.glsl</u> shader file.

### Low frequency noise
A new texture under <u>game directory/core/textures/**core_fog_clouds.tga**</u> is loaded by the renderer and passed into the fog fragment shader. It's purpose is thicken or thin the final density of the fog, and alter the sampled depth to break up banding.

Relevant uniforms:
```glsl
uniform vec4 avFogNoiseParams; // X = time, Y = tex scale, Z = density, W = depth
uniform vec2 avFogAnimSpeed;
uniform vec2 avFogNoiseOffset;
```

Note that ```avFogNoiseOffset``` contains values generated based on camera position and rotation.

### High frequency noise
Controlled by the uniform float variable ```afDitherScale```. Intended to control low-frequency noise / dithering.

***************************************************
# Separate Environment Map Composite Shader
**Keyword(s):** Rendering, Engine, Modding

## Impact
* Modders can decide for ```CubeMap```'s in their materials to not be affected by lights.

## Info
New material variable ```EnvMapAffectedByLights``` allows or disallows _cube maps/environment maps_ to be affected by lights. This comes in handy when the cube map is not used as a surface property of the material, but rather an imitation of space _behind_ the surface, such as windows.

If ```EnvMapAffectedByLights``` is ```true```, the solid fragment shader renders the cube map onto a separate texture, before lights are added, to composite it onto the screen afterward (using <u>deferred_envmap_composite_frag.glsl</u>).

***************************************************
# Illumination Texture Affected by Light Level
**Keyword(s):** Rendering, Engine, Modding

## Impact
* Using the new ```IllumAffectedByLightLevel``` boolean variable for materials, modders can force illumination texture brightness to variate based on the object's current light level.

***************************************************
# Accelerated Line Rendering
**Keyword(s):** Rendering, Engine, Game, Editors, Performance

## Impact
* Modders can appreciate faster engine line rendering in the game's _physics debug_, and the editors' _mesh selection_.

## Info
A _Render Functions_ and _Low Level SDL Graphics_ path using the new ```DrawLines()``` benefits from GPU-accelerated batched line rendering.  

Originally, every line was rendered individually; now, multiple lines are batched to be rendered at once.

***************************************************
# Automatic Custom Resources
**Keyword(s):** Editors, Game, Modding

## Impact
* Working on a custom story in the level editor automatically adds custom assets to its the loaded resources.
  * Loading a custom map filled with custom assets should properly load and show them.
  * Loading a custom map filled with custom assets also populates the _Static Objects_ and _Entities_ object browsers ready to be placed.  
* Loading a map through the game's debug menu automatically identifies the root of the mod and adds its assets to the loaded resources.
  * Loading a map that belongs to a _Full Conversion_ mod from within the base game also properly updates needed _.CFG_ files based on its <u>main_init.cfg</u>.

## Info
A new variable ```AdditionalResourcesRootIdentifier``` inside <u>resources.cfg</u> names a file that, when found in a folder, marks that folder as the root of a project. For example, setting ```AdditionalResourcesRootIdentifier``` to <u>custom_story_settings.cfg</u> separates projects (custom stories or full conversions) and loads custom assets and resources based on that file.  

The new variable is located in <u>resources.cfg</u>:
```xml
<Resources AdditionalResourcesRootIdentifier="custom_story_settings.cfg">
    <!-- actual resources here -->
    <!-- actual resources here -->
    <!-- actual resources here -->
</Resources>
```

Custom static objects and entities are tagged with [EX] in the level editor object browsers:
|           | Static Object     | Entity            |
|-----------|-------------------|-------------------|
| Vanilla   | mansionbase       | furniture         |
| Custom    | [EX] mansionbase  | [EX] furniture    |

***************************************************
# Added GLTF/GLB support
**Keyword(s):** Editors, Engine, Modding

## Impact
* Modders can now use GLTF/GLB models for custom assets.
* The engine offers an alternative path for 3D models as DAE files become more rare.

## Info
Implemented using cgltf. Working with GLTF files is mostly identical to legacy DAE. The main difference is in animation handling.  

Unlike DAE that requires separate animated model files, GLTF models use _animation clips_ inside the animated model. Result being that an animated model with five separate animations needs five-to-six model files for legacy DAE, but only one for GLTF.

**Model Viewer**  
When a GLTF model is loaded, the _animations_ dropdown is populated by the animation clips inside the GLTF model file.

**Model Editor**  
_Entity animations_ for GLTF are set up the same but instead of adding model animation files manually, the user chooses them from a dropdown list populated by animations extracted from the GLTF model file.  

The _test window_ was similarly updated to populate the _animations_ dropdown to show GLTF animation clips as independed animations.

***************************************************
# Sound Effects
**Keyword(s):** Game, Engine, Sound

## Impact
* Adds reverb, HRTF, and occlusion.

## Info
### Reverb
Through OpenAL soft, the game now supports the reverb effect. The game creates three auxiliary slots for _Small, Medium,_ and _Large_ reverb effect variations. Variables for these effect are loaded from the <u>game directory/sounds/**SoundEffects.dat**</u> file which also makes the effects customizable.  

Modders can place new _Reverb Areas_ into their maps  and choose the reverb size for each reverb area via a dropdown menu from _Small_ to _Large_. Once the player collides with a placed _Reverb Area_, based on the chosen reverb size, the auxiliary slot swaps to make the appropriate reverb effect variation audible. Reverb Areas smaller in _reverb size_—**not** physical size—are prioritized.

_Sound entity_ files (.SNT's) received an additional boolean variable ```Reverberate``` to force disable reverb on specific sounds no matter wether a reverb effect is currently active:
* e.g. ```Reverberate="False"``` or ```Reverberate="True"``` but leaving out the variable is valid too which defaults to ```True```.

### HRTF
OpenAL Soft provides HRTF (_or spatialization_) which is now registered inside OpenAL on the engine's side and hooked into the game's [_options window_](#hrtf-option); however, whether this feature will prove to function for everyone remains untested.

### Occlusion
Finished writing unfinished sound occlusion code that shot physics rays to determine whether a sound should be 'blocked'. Ensured the present variables ```Blockable``` and ```BlockVolumeMul``` for .SNT's, and ```BlocksSound``` for .ENT's stayed relevant.

Rays direction was changed to start at the listener shooting towards the tested sound. Paired with newton's [surface thickness](#surface-thickness), this _decreased_ the chance for back-face culled geometry, and infinitely thin geometry, to report no collision even if the ray passes through.

The occlusion code distinguishes between _one-shot_ (short) and long (or looping) sounds for ray prioritizing to save performance. One-shot sounds request a physics ray to be shot and tested immediately, while looping sounds shoot rays and update occlusion periodically.

Note that occluded sounds, are by default, hard-coded to apply the muffle filter to dry sound only. Controlled by 
```BLOCK_SOUND_FILTER_FLAG_DRY_ONLY```, ```BLOCK_SOUND_FILTER_FLAG_WET_ONLY```, and ```BLOCK_SOUND_FILTER_FLAG_DRY_WET``` in <u>sources/sound/**SoundHandler.cpp**</u>.


***************************************************
# Extended Scripting
**Keyword(s):** Game, Modding, Architecture, Scripting

## Impact
* Expands map scripting functionality for modders by *at least* [175 new script functions](#new-script-functions-names-list).
* ```array<T>``` syntax is now supported.
* Multiple .HPS files can be linked using ```#include```.
* The game can generate a list of all script functions with documentation.
* _Modders_ no longer receive a fatal error from script compilation error.
* New ```OnUpdate()``` and ```OnItemAction()``` global callbacks.

## Info
### New script functions
Refer to my website for all script functions with descriptions and parameter explanations [here](https://www.scriptfuncs.amnesia.justletmedie.com/). Alternatively, [generate](#2-generating-the-files) the <u>as.predefined</u> file for AngelScript, or generate the <u>hpl20.code-snippets</u> for VS Code, or <u>hpl20-script-api.json</u> for my custom scripting extension for VS Code to get a complete list of all functions including auto-complete. Or just inspect the source code file <u>amnesia/src/game/LuxScriptHandler.cpp</u>.

### Scripting documentation

#### 1. Info
The game can generate three types of script-functions-related files in <u>game directory/scripts/</u>:  
* <u>as.predefined</u> used by the **AngelScript Language Server**,
* <u>hpl20.code-snippets</u> used by **VS Code** for code snippets,
* and <u>hpl20-script-api.json</u> used a custom _HPL2.0 Scripting Extension_ for VS Code that comes with [Amnesia: The Dark Descent - Remastered 2.0](https://www.amnesia.justletmedie.com).

This is possible through extended script function registration.  

**Before:**
```cpp
AddFunc("void PlayMusic(string &in asMusicFile, bool abLoop, 
        float afVolume, float afFadeTime, int alPrio, bool abResume)",
        (void *)PlayMusic);
```
**After:**
```cpp
AddFunc((void*)PlayMusic, cScriptFuncDefinition(
		"void PlayMusic(string &in asMusicFile, bool abLoop, 
        float afVolume, float afFadeTime, int alPrio, bool abResume)",
		"Plays music.",
			{	
                "The music file name.",
				"Whether to loop the music.",
				"The volume the music plays at.",
				"The speed at which the music reaches full volume.",
				"The priority value for the music.",
				"False: the music track will restart from the beginning if interrupted."
            }   
        ));
```

The latter can be used to generate (<u>as.predefined</u> example):
```angelscript
/// Plays music.
/// @param asMusicFile The music file name.
/// @param abLoop Whether to loop the music.
/// @param afVolume The volume the music plays at.
/// @param afFadeTime The speed at which the music reaches full volume.
/// @param alPrio The priority value for the music.
/// @param abResume False: the music track will restart from the beginning if interrupted.
void PlayMusic(string &in asMusicFile, bool abLoop, float afVolume, float afFadeTime, int alPrio, bool abResume);
```  

#### 2. Generating the files
Toggle the desired of the following variables to ```true``` inside  
<u>documents/frictionalgames/Amnesia.2.0/main/**main_settings.cfg**</u>:  
```xml
<Scripts
    GenerateAngelScriptPredefined   = "false"
    GenerateCodeSnippets            = "false"
    GenerateScriptApiJson           = "false"
/>
```

### No script fatal error
Normally, even if debugging, getting an .HPS error crashes the game through a fatal error. Now, if the modder is in [developer mode](#developer-mode), or at least has the _debug menu_ enabled, the map loads normally and the _Script Output Window_ is opened automatically printing out the error.

### On item action callback
A global callback ```OnItemAction``` runs when player _uses_ an item.
```angelscript
////////////////////////////
// Run on item action.

void OnItemAction(string& in asItem)
{

}
```
Registered events:
* **Puzzle item:** selection inside the inventory. _Not_ usage in the world.
* **Lantern:** When toggled inside the inventory.
* **Health potion:** When successfully consumed.
* **Sanity potion:** When successfully consumed.
* **Oil potion:** When successfully used to refill the lantern.
* **Diaries & Notes:** When opened an existing entry in the journal.
  * Name for ```asItem``` arguement is stripped: 
    * ```Note_MyNote_Name``` → ```MyNote```
    * ```Diary_MyDiary_Name``` → ```MyDiary```
* **Coins:** When the player selects _Yes_ in a chest message.
* **Tinderboxes:** When the player successfuly lights an unlit lamp using a tinderbox.

### On update callback
Implementation _borrowed_ from the original [Amnesia: Remodded](https://github.com/NB-NutBoi/Amnesia-Remodded).  
* Syntax: ```OnUpdate(float afTimeStep)```. 
* Called every frame. 
* The float arguement represents the current step size and [varies per frame](#variable-timestep).

### Include directive
Modders can use ```#include [filename].[ext]``` to link multiple .HPS files for scripting purposes. Using the ```../``` parent directory reference allows to move _up_ directories: ```#include ../../../[filename].[ext]```.

***************************************************
# Extended Setting Options
**Keyword(s):** Game, Accessibility

## Impact
* Provides players with additional or improved settings inside the game's _Options_ window
 
## Info

### Restart Prompt
Player can restart the game when prompted after changing a setting that requires a restart.

### Game
#### Crosshair compensation
This new toggle controls whether the crosshair should move on the screen opposite to the player's character head movement.

#### Crosshair type
Players can now switch between simple, original, and modern crosshair types.  

The modern crosshair type always renders the base central crosshair dot in the center with specific interact state icons offset in 2D. [See the <u>game.cfg</u> variables](#modern-crosshair-type).

The modern crosshair type re-uses the existing icons, so no new resources are required.

#### 'Item picked up' message style
A new dropdown menu was added to choose between a new HPL3-style animted item pick up message using the item's inventory graphic icon, and the original '_Picked up [item name]._' message.

#### Animated subtitles
A toggle was added that enables or disables the new [revealing subtitles](#animated-subtitles-1) animation for subtitle text. If enabled, subtitle text appears letter-by-letter.

### Graphics
#### Display mode
Changed the binary fullscreen toggle to a dropdown containing three (one new) display modes:
* Windowed,
* fullscreen,
* borderless (new).

Internally, borderless maps to ```SDL_WINDOW_BORDERLESS```.

#### Field of View Multiplier
Players can multiply the base game [field of view](#field-of-view-details) value using a new slider.

#### Shadows
Simplified shadows into a single dropdown.

#### Motion blur
The game now registers an additional [image trail](#expanded-the-imagetrail-post-effect-shader) post effect for motion blur.

| Setting | Off | Events | Gameplay | Always |
|--|--|--|--|--|
|Image trail | No | Yes | No | Yes |
|Motion blur | No | No | Yes | Yes |

#### Transparency quality
Controls the quality of transparent objects, water planes, and particles.  
* The _low_ setting disables most graphical effects.
* _Medium_ enables water reflections and makes [transparent objects react to lights](#lights-affect-transparent-objects) in the environment.
* _High_ adds foam to water, soft particles, and physics for particles.

#### Sharpness slider
A new slider controls how strong the [sharpness shader](#sharpen-post-effect-shader) is.

#### Fog dithering toggle
Added toggle for a [new fog shader addition](#extended-fog-shader), that breaks up banding with low and high frequency noise.  

#### Light source shadows
Players can toggle shadows of all relevant lights casting shadows inside the _light source entity file_. The game scans all child lights of the current light source hand object and toggles their shadow casting _on_ or _off_.

### Input
#### Input smoothing
Players can now toggle input smoothing for both mouse and gamepad with the addition of controlling the smoothness factor.  

Mouse smoothing implementation was rewritten to be framerate independent (gamepad lacked equivalent smoothing completely).  

```BaseMouseSmoothStrength``` and ```BaseGamepadSmoothStrength``` are developer defaults defined inside <u>game.cfg</u>. ```SmoothMouseStrength``` and ```SmoothGamepadLookStrength``` are multipliers of the base strength controlled by the player through the game options window.

#### Deadzone slider
Players can now control the deadzone for thumbsticks to mitigate potential stick drift.

#### Gamepad icons choice
Players can now choose from [two alternatives for gamepad icon rendering](#added-alternative-gamepad-icons).

#### Toggle run
A new checkbox under the _input_ tab toggles between having to hold the _run_ button to run, and having to press it just once.  

See [run toggle](#run-toggling).

### Sound
#### Voice volume slider
Controls the volume of _voices._ Affects sounds played through _narrated journal entries, effect voice, flashback voice,_ etc.  

This option does not account for incorrectly setup narration in custom stories, such a sounds that would normally be considered a _voice_ played through means designed to play general sound effects. The slider will have no effect over those sounds.

#### Music volume slider
Control the volume of _music_. Affects sound streams play through _play music_.  

Same as for voices—this option does not account for _music_ played through means intended to play general sound effects.

#### Reverb, HRTF, and occlusion
Controls optional effects for sounds. 
##### Reverb option
[Reverb](#reverb) will **only** work in maps which have _Reverb Areas_ set up. For the reverb effect there is no automatical resolution algorithm for room sizes.
##### HRTF option
It is entirely possible the [HRTF](#hrtf) toggle will have no effect for certain users depending on the hardware.
##### Occlusion option
Controls a [muffle filter](#occlusion) applied to sounds occluded by geometry such as sounds coming from behind a wall.

***************************************************
# Improved Gamepad Features
**Keyword(s):** Game, Gameplay, Accessibility

## Impact
* Significantly better gamepad gameplay experience for players.

## Info
### Fixed movement
Game now recognizes analog input from the left stick. It now controls the speed of movement instead of just the direction. Moving the stick only slightly moves the player's character at a slower speed.

### Fixed diagonal look snapping
Fixed a tendency of the right stick to snap to diagonals due to incorrect horizontal and vertical input processing.

### Aim assist
Added subtle aim assist for picking up items with a gamepad.

### Object rotating
Rotating a held object with a gamepad is now reserved for the D-Pad. Since this action can only be done during the _interact grab_ player state, all  D-Pad directions can still be bound to other actions.

### Running
For greater comfort, running now supports a [toggle mode](#toggle-run).

### Fixed button binding
* Previously the same button pressed to initiate a binding could also register as the input to bind.
* The ```B``` button can now be bound.
* Analog sticks can't accidentally interfere with binding anymore.
* Hardcoded binds are now properly recognized.

### Fixed gamepad UI navigation
As a bonus this also naturally extends to keyboard navigation.
* Possible to navigate the _custom stories_ window.
* Possible to use sliders in _options_ window.

### Adjusted inventory controls
The [inventory controls were changed](#changed-inventory-contols) to be less awkward for players using a gamepad.

### Input icons
See [alternative icons](#gamepad-icons-choice).

### Smoothing
See [smoothing](#input-smoothing).

### Deadzone
See [deadzone](#deadzone-slider).

***************************************************
# Difficulty Levels
**Keyword(s):** Game, Gameplay, Modding, Accessibility

## Impact
* Modders can implement per-difficulty logic.
  * Game can automatically switch between difficulty-level-specific language entries.
* Players can choose what difficulty to play the game at.

## Info

The original _hard mode_ is no longer supported.

### Dynamic language entries
Modders can override any language entry by adding the suffix ```_DifficultyLevelEasy``` or ```_DifficultyLevelHard``` to their categories inside their language files to display different language entries based on the player's current difficulty level. Example:

The modder shows an on-screen message:
```angelscript
void SomeFunction()
{
  SetMessage("MyMessages", "MyMessageText", -1.0f);
}
```
They do not have to manually check for the current difficulty level and switch language entries manually, instead, they can use difficulty level overrides:

```xml
<CATEGORY Name="MyMessages">
  <Entry Name="MyMessageText">The door is locked, find the key.</Entry>
</CATEGORY>

<CATEGORY Name="MyMessages_DifficultyLevelEasy">
  <Entry Name="MyMessageText">The door is locked, find the key located in the Archives.</Entry>
</CATEGORY>

<CATEGORY Name="MyMessages_DifficultyLevelHard">
  <Entry Name="MyMessageText">The door is locked.</Entry>
</CATEGORY>
```

Now, when the '```SomeFunction()```' function runs and shows the on-screen message using the ```SetMessage(...)``` script function:

| Difficulty level: | Easy | Normal | Hard |
|--|--|--|--|
| Message shown: | "The door is locked, find the key located in the Archives." | "The door is locked, find the key." | "The door is locked." |

Modders can override almost any language entry shown when a game session is running (i.e., outside the menus—difficulty levels are only available when in-game). This includes anything from mementos, hints, notes, diaries, and item names and descriptions.  

If an override does not exist; i.e., no ```_DifficultyLevelEasy``` or ```_DifficultyLevelHard``` was created for a language category, all difficulty levels read the same base category without the overrides.

### Hard flashbacks 
Normally, when the player enters a flashback area, a flashback plays. This gives the player temporary immunity from enemies. On hard however, the flashback is queued if the player is considered in potential danger because of an enemy. Once the danger subsides the queued flashback or flashbacks play automatically in the correct order.

### Hard enemies 
* Can [kick doors](#door-handling) open.
* Can [remember player positions](#enemy-memory) and [backtrack](#backtracking).
* Can get [agitated](#agitation-system).
* Can [see held objects](#object-detection) and the player's [lantern](#light-detection).
* Can [recognize thrown-object distractions](#distraction-awareness).
* Can [dynamically startle](#dynamic-startle).
* Can [track the player](#player-tracking).

### Sounds heard by enemies
See [difficulty specific enemy-hearable sounds](#enemy-sound-data).

### Enemy glow
See the [enemy glow section](#enemy-glow-1) in enemy updates.

### Item randomization
See [difficulty specific item randomization](#minimum-difficulty).

### Inventory player status visibility
See [difficulty specific inventory player status visibility](#difficulty-gated-player-status).

### Quest logs
See [difficulty gated mementos](#difficulty-gated-mementos).

On the easy difficulty level, the _quest added message_ shows for double the duration with an [additional button prompt](#conditional-button-prompt) for opening the quest log section in the journal.

### Hard light source
On the hard difficulty level, the following events cause the lantern's light to dim:
* Oil amount,
* jumping,
* running,
* and [flicking](#flicking).

### Interactions
Interacting with certain types of objects on the _normal_ and _hard_ difficulty levels requires the object to be inside the camera frustum. Relevant states:
* interact grab,
* interact push,
* interact swing door (hard-only),
* interact rotate base,
* interact slide.

### Hard saving
As a homage to Penumbra, on the hard difficulty level, [players save via emotion stones](#expanded-emotion-stones).

Saving on hard requires finding an emotions stone and cliking on it. Once saved through that particular emotion stone, it cannot be used to save anymore and another must be found.  

[Two types of emotion stones](#emotion-stones-as-save-points) can exist. Ones that have a certain flag enabled making them write a _checkpoint save_ and ones that do not which create a general, _'resume'_, save.

#### Resume saves
Resume saves, or saves written via an emotion stone with the _checkpoint save_ flag disabled, are saves that merely save the player's current progress but **do not** set a checkpoint.

#### Check point saves
When a checkpoint save is set via an emotion stone with the _checkpoint save_ flag enabled, a type of hard difficulty save is written that grants a permanent checkpoint.  

### Hard death
Once the player dies on the _hard difficulty level_ all of the saves they made in the current session (determined by the current [hard session ID](#hard-difficulty-saves)) are deleted **except**:
* [Check point saves](#check-point-saves) and all [resume saves](#resume-saves) that precede that the last/youngest check point save.

Put simply, every _resume save_ made before a _check point save_ is safe. Every _resume save_ made without a subsequent _check point save_ is subject to deletion.
```text
Player dies
- Resume save #07       [DELETED]
- Resume save #06       [DELETED]
- Resume save #05       [DELETED]
- Check point save #01  [KEPT]
- Resume save #04       [KEPT]
- Resume save #03       [KEPT]
- Resume save #02       [KEPT]
- Resume save #01       [KEPT]
```

No check point save:
```text
Player dies
- Resume save #07       [DELETED]
- Resume save #06       [DELETED]
- Resume save #05       [DELETED]
- Resume save #04       [DELETED]
- Resume save #03       [DELETED]
- Resume save #02       [DELETED]
- Resume save #01       [DELETED]
```

The actual death sequence changed too, read more [here](#hard-difficulty-death).

### Variable ambient light
Read more [here](#player-darkness-ambient-light).

### Hard healing
On hard, consuming a healing item heals gradually rather than instantly.

### Hard bleeding
As soon as the player's health drops below ```50.0``` bleeding starts and continues every 30 seconds four times in a row. Enemies on hard can [track](#player-tracking) these bleed points.

### Hard damage splat
When on hard, [the damage splat can linger on the screen longer](#hard-difficulty-fade-speed).

### Item props highlighting
Based on the difficulty level, item props can be easier or harder to spot:

| Difficulty level | Glow (unfocused) | Glow (in focus) | Max. Distance |
|--|--|--|--|
Easy | 150% | 225% | 8m |
Normal | 100% | 100% | 4m |
Hard (lantern drawn) | 75% | 56% | 4m |
Hard (lantern holstered) | 75% | 56% | 3m |
Hard (lantern holstered + in darkness) | 75% | 56% | 2.5m |

### Custom Hard Difficulty General Load Screen Image
See [hard-difficulty-specific general load screen image](#hard-general-load-screen-image).

***************************************************
# Extended Game Configuration
**Keyword(s):** Modding, Game, Gameplay

## Impact
* Provides modders with greater freedom of gameplay customization.
* Some variables are also tied to completely new features.

## Info
### Character body move to mouse multipliers
* (float) ```[entity subtype]_CharBodyMoveToMouseMul```
* Controls how much the player's character body movement translates into simulated mouse movement. Put simply, these variables control how strongly should objects be affected by the player moving.
  *  Example: Higher values for ```SwingDoor_CharBodyMoveToMouseMul``` allow the player to open/close doors by walking.

### Player movement
* ```JumpCooldown``` in the ```Player_Movement_Normal```: controls the [cooldown between individual jumps](#fixed-jump-spamming).
* ```FallDamageLadderBounceBackAmount``` under ```Player_General``` controls [ladder-specific fall damage knockback](#knockback).
* ```JumpOffStartForce``` under ```Player_Movement_Normal``` control the jump-off force. Used, for example, in the [ladder climbing logic](#jumping-on-a-ladder).

### Player hands
See more in [player camera and hand modifiers](#player-hands-modifiers).

### Action roll
* ```[player action]ActionRollAmount```
* ```[player action]ActionRollSpeed```
* Controls a generally subtle and short camera roll effect that plays _on_ a certain player action.
    * Example: ```JumpActionRollAmount``` controls the effect's strength when the player jumps. ```JumpActionRollSpeed``` would control the speed.
    * Supported actions are: Jump in ```Player_Movement_Normal```, Crouch ```Player_Movement_Normal```, Draw in ```Player_Lantern```, Throw ```Player_Interaction```
      * Note that throw is also scaled by the thrown object's mass.
      * Ground bounce also plays the effect, but is entirely dependent on the height of the fall that prompts a _ground bounce_ event.

### Player darkness ambient light

```xml
<Player_Darkness
  ...
  AmbientLightRadiusDifficultyFactor		= "1.2"
  AmbientLightFalloffMap					= "light_falloff_in_darkness"
  ...
/>
```

* ```AmbientLightFalloffMap``` allows custom light falloff map for the point light present when the player stands in darkness.
* ```AmbientLightRadiusDifficultyFactor``` controls the per-difficulty difference in the radius of the light present when the player stands in darkness.
  * **Easy**: multiplies by this value.
  * **Normal**: ignores this value.
  * **Hard**: divides by this value.
 
### Player fears
The ```Player_Fears``` section currently only contains variables for the [Fear of Dark](#fear-of-dark) mechanic:

```xml
<Player_Fears
  FearOfDark_MinSanityMul         = "0.5"
  FearOfDark_IncreaseSpeed        = "0.075"
  FearOfDark_DecreaseSpeed        = "0.1"
  FearOfDark_MaxLightExposureTime = "5.0"
/>
```

* ```FearOfDark_MinSanityMul``` defines the multiplier to apply to all sanity decrease when the player is at 0% fear of dark. This value is intended to be lesser than ```1.0```.
* ```FearOfDark_IncreaseSpeed``` how fast fear of dark increases when in darkness.
* ```FearOfDark_DecreaseSpeed``` how fast fear of dark decrease when near a light source.
* ```FearOfDark_MaxLightExposureTime``` defines how long does fear of dark _not_ increase after being near a light source for a suffcient amount of time.

### Automatic sanity boosts
Players now receive automatic sanity boost performing certain actions when playing the game. Read about the events [here](#automatic-sanity-boosts-1).

Modders can use the following variables to tune the sanity added per event. It's recommended to use smaller values:

```xml
<Player_Sanity
  ...
  SanityAddItemPickup       = "2.0"
  SanityAddItemUse          = "4.75"
  SanityAddDiaryPickup      = "6.0"
  SanityAddNotePickup       = "2.75"
  SanityAddEnemyEvasion     = "3.5"
  SanityAddEnemyFlinch      = "2.0"
  SanityAddEnemyDistraction = "2.5"
  SanityAddMemoryStone      = "15.0"
  SanityAddTinderboxUse	    = "2.0"
  SanityAddHealed           = "5.0"
  SanityAddLanternRefill    = "4.0"
  SanityAddFlashback        = "10.0"
  SanityAddQuestComplete    = "8.0"
  SanityAddQuestAdd         = "2.0"
  ...
/>
```

The variable below, ```SanityAddEffectThreshold```, controls the minimum sanity added amount required for the sanity flash effect to be played. This threshold is only relevant to new automatic sanity add events.

```xml
<Player_Sanity
  ...
  SanityAddEffectThreshold  = "100.0" 
  ...
/>
```

### Health flash
Simliarly to the _sanity gain flash effect_, healing now creates a visual effect using the [updated flash effect](#updated-flash-effect). The color of this effect can be controlled using the new ```HealthGain_Color``` color variable:
```xml
<Player_General
  HealthGain_Color = "0.20 0.32 0.26 1"
/>
```

### Flashback flash
The color of the [flash effect](#updated-flash-effect) played on entering a Flashback area can now be controlled through the ```FlashbackFlashColor``` variable:

```xml
<Player_General
  FlashbackFlashColor = "1.0 1.0 0.88 0.3" 
/>
```

### Item prop highlight rendering
The <u>game.cfg</u> file contains new variables under the ```Item``` category that controls the item highlighting for pick-up-able item props:

```xml
<Item
  ItemOscillSpeed           = "1.0"
  ItemBaseSurfaceGlowMul    = "1.0"
  ItemBaseEdgeGlowMul       = "1.0"
  ItemFocusedSurfaceGlowMul = "2.0"
  ItemFocusedEdgeGlowMul    = "2.0"
/>
```

* ```ItemOscillSpeed```: Oscillation (flashing) speed of the effect.
* ```ItemBaseSurfaceGlowMul```: How much the _surface_ of the prop glows.
* ```ItemBaseEdgeGlowMul```: How much the _edges_ of the prop glow.
* ```ItemFocusedSurfaceGlowMul```: How much the _surface_ of the prop glows when in focus.
* ```ItemFocusedEdgeGlowMul```: How much the _edges_ of the prop glow when in focus.

The surrounding light level, [difficulty level](#item-props-highlighting), and distance from the camera all contribute to the final look.

### Modern crosshair type
The new modern crosshair type renders both the crosshair _and_ the interact icon at the same time. This requires 2D offsets for each icon.

Note that the ```push``` type now has an additional two-hand variant: <u>hud_crosshair_over_pushtwohand.tga</u>. The original, one-hand variant is only used when the player has their lantern drawn.

```xml
<Player_Interaction
  ...
  GrabModernCrosshairOffset       = "24 57"
  PushModernCrosshairOffset       = "70 1"
  PushTwoHandModernCrosshairOffset= "0 0"
  IgniteModernCrosshairOffset     = "0 48"
  PickModernCrosshairOffset       = "85 7"
  LevelDoorModernCrosshairOffset  = "50 27"
  LadderModernCrosshairOffset     = "0 92"
  ItemModernCrosshairOffset       = "0 164"
  ...
/>
```

### Hand object name
The hand object name is no longer hard-coded to be the ```"lantern"``` string. The name is now loaded from inside the <u>game.cfg</u> file:

```xml
<Player_Lantern
  ...
  HandObjectName = "lantern"
  ...
/>
```

### Base game music volume
The variable ```BaseGameMusicVolume``` in <u>game.cfg</u> defines the base game music volume.

```xml
<Sound
  BaseGameMusicVolume = "1.0"
/>
```

***************************************************
# Expanded Game Debugging
**Keyword(s):** Game, Editors, Modding, Debugging

## Impact
* Modders have access to more useful information about the game, engine, and scripting.
* Modders have access to more useful tools for faster debugging and testing.

## Info
### Script output
The script output window was formatted and color coded for better readability: **errors** in red, **warnings** in yellow, and **info** in gray. The window now also automatically opens if the scripts were recompiled and the compilation failed. If the modder desires to open the file for editing, the new _open file_ button opens it when clicked.

### Game info
The new checkbox for _game info_ prints out all local and global variables created through the ```LocalVar``` and ```GlobalVar``` script functions. This includes their name, value, and how many of them exist.

_Game info_ also shows the current difficulty setting the game logic and scripts run on.

### Performance info
_Show FPS_ now also shows the current simulation step size (```TimeStep```) for debugging purposes. See [variable timestep](#variable-timestep).

### Player info
The player info now shows more information, including the new [fear of darkness](#fear-of-dark), [lantern brightness multiplier](#hard-light-source), and whether the player has been _detected this playthrough_ (or since the last detection reset).

The _player info_ checkbox additionally renders step-climbing rays cast by the ```iCharacterBody``` class:
* **Yellow lines**: (vertical rays) test whether a raised obstacle can be walked on.
* **Green lines**: (horizontal rays) test whether a raised obstacle is slopped enough to justify step-climbing.
* **Magenta/red spheres/lines**: contact points and surface normal direction.

### Script debug
The original ```ScriptDebugOn``` variable inside <u>user_settings.cfg</u> now connects to a new checkbox allowing to toggle it during gameplay without restarting the game and manually editting the .CFG file.

### Difficulty setting
Difficulty setting can be switched anytime for debugging purposes by choosing one from the new dropdown, no matter what difficulty the session was started on.

### Game restart
Pressing the new _restart game_ button is instant, skips the menu, and loads the same map. Note that it starts a [developer mode](#developer-mode) session.

Helpful for game changes that require a restart; examples include: configuration changes, assets changes, resource changes, and shader changes which usually need a full game restart for to reflect properly.  

### Optional game reset
Normally, when a map is loaded manually through the _Load map_ button, the game resets. This means all gameplay session progress is reset. The new **_Reset Game on map load_** checkbox allows to preserve everything and enter the chosen map as if entered naturally through a _Level Door_.  

This is particularly useful when a modder is debugging a whole game session, not just individual maps.

### Cross-mod map loading
Modders can switch between the *base game*, *custom stories*, and *full conversions* simply by loading a map that belongs to that particular mod.

#### Notes
* This can trigger a game restart (usually to update resources and read configuration).
* This is possible thanks to [automatic custom resources](#automatic-custom-resources).

### Fly Camera
* The fly camera now correctly disables itself on map load. 
* Pressing ```V``` switches to the fly camera. Pressing again teleports the player to the camera position. This feature—_'teleport to camera'_- also received its own button.
* The fly camera speed slider handle was enlarged for usability.
* Fixed fly camera control bug when in _sanity collapse_.

### Slow motion
The debug menu now has a new checkbox for slowing down the simulation. It uses the same ```F3``` shortcut which cycles through in this order: **fast forward** → **slow motion** → **normal speed**.

### Game testing
A map can quickly be tested using the new ['Run' main menu item](#run-main-menu-item) inside level editor. When clicked, the map currently loaded inside the level editor will open in a newly launched game instance in [developer mode](#developer-mode).

### Developer mode
Developer mode is an automatic development environment independent from the main game. Modders can customize the settings used for the developer profile using the newly read <u>config/**default_dev_main_settings.cfg**</u>.

* When inside developer mode, it's impossible to switch profiles. Comparably it is not possible to enter the developer profile through the _profiles_ game window.
* The developer profile has a reserved <u>__developer_</u> folder in the main game save folder.
* To enter developer mode, use the new ['Start Map' menu item](#start-map-item) in the level editor.

### Bonus
#### Faster physics debug rendering
Uses the [new batched line rendering path](#accelerated-line-rendering) with a frustrum check.

***************************************************
# User Mods Changes
**Keyword(s):** Game, Architecture, Resources, Modding

## Impact
* Players can launch full conversions from the custom story window.
* Modders can disable the [new difficulty levels](#difficulty-levels) for their full conversions.
* Modders can inform the player whether their _custom story_ does, or does not, support the [new difficulty levels](#difficulty-levels).
* Modders can disable custom stories for their full conversions.
* Modders can force their full conversions to only show _own_ custom stories.

## Info
* This modified source code is compatible with vanilla game custom stories and full conversions. 
* Custom stories and full conversions made for this modified source code are not compatible with the vanilla Amnesia: The Dark Descent.
* As mentioned in the [_saves_ section](#polished-save-files), game sessions are not compatible across _this_ and vanilla builds.
* Whether custom stories and full conversions will be playable and completable depends on the _game implementation_ for this modified source code.

### Mod type differentiation
The game now differentiates and tags mods based on whether they were loaded from the workshop path or from the base game directory and whether they are classic custom stories or full conversions.  

Custom stories launch normally inside the current game instance, while full conversions restart the game loading the full conversion's _custom main init. configuration file_.

### Local custom stories
Modders can force their full conversion mods to only list those custom stories in the custom stories window, that are located inside the full conversion directory.

<u>main_init.cfg</u>:

```xml
<Variables
	...
	ShowLocalCustomStoriesOnly = "true"
	...
/>
```

### Hiding custom stories

Modders can now hide the _custom stories_ top menu option through their custom <u>main_init.cfg</u> if they wish.
```xml
<Variables
  ...
  AllowCustomStories = "true"
  ...
/>
```

### Optional difficulty levels
#### Full conversions
Modders can opt out of the [new difficulty levels](#difficulty-levels) toggling the ```AllowDifficultyLevels``` attribute inside their custom main init. configuration file (usually <u>main_init.cfg</u>): 

```xml
<Variables
  ...
  AllowDifficultyLevels 		= "true"
  ...
/>
```

Note that the boolean variable ```AllowHardMode``` is still read for compatibility reasons should ```AllowDifficultyLevels``` fail to parse. Although in this case, the variable becomes misleading as ```AllowHardMode``` would _not_ enable the legacy _hard mode_ but _all_ the new difficulty levels.

#### Custom stories
For classic custom stories, inside the <u>custom_story_settings.cfg</u> configuration file, a new boolean variable ```SupportsDifficultyLevels``` defines whether the custom story was designed with the [new difficulty levels](#difficulty-levels) in mind.  

If not, the player is informed when starting the mod.

```xml
<Main
  ...
  SupportsDifficultyLevels = "false"
  ...
/>
```

***************************************************
# Polished Save Files
**Keyword(s):** Game, Saving

## Impact
* Most importantly, Remastered 2.0 save files _are not_ compatible with original Amnesia save files.  
* Game provides a more readable and informative save file name formatting.
  * Players can see the save's [play time](#play-time-tracker).
  * Players can easily differentiate between save file _types_.
  * Months are written explicitely and localized.
* Only auto-saves are automatically deleted.
* New [flashback save handling](#flashback-saves-1).
* New [hard difficulty](#difficulty-levels) save handling.

## Info
### Formatting
**Before:**  
* Type: ```AutoSave``` or ```HardMode```, 
* map name, 
* date and time;
* example: ```AutoSave - Entrance Hall - 16/11-2026 21:30:45```.  

**After:**  
* Type: ```AUTO```, ```MANUAL```, ```HARD```, ```FLASHBACK```, ```QUICK```,
* map name, 
* date with written months,
* save [play time](#play-time-tracker); 
* example: ```AUTO - Entrance Hall - 16 November 2026 - 1:23:45```.   

To localize months, use the newly loaded language entries:

```xml
<CATEGORY Name="Save">
  <Entry Name="January">January</Entry> 
  <Entry Name="February">February</Entry> 
  <Entry Name="March">March</Entry> 
  <Entry Name="April">April</Entry> 
  <Entry Name="May">May</Entry> 
  <Entry Name="June">June</Entry> 
  <Entry Name="July">July</Entry> 
  <Entry Name="August">August</Entry> 
  <Entry Name="September">September</Entry> 
  <Entry Name="October">October</Entry> 
  <Entry Name="November">November</Entry> 
  <Entry Name="December">December</Entry> 
</CATEGORY>
```

### Save types
#### Auto saves
Ordinary save files created automatically by the game. Importantly, from now on, this is also the only save type affected by the automatic cleanup using the ```MaxAutoSaves``` value from, <u>game.cfg</u>.
#### Flashback saves
See [flashback saves](#flashback-saves-1). Flashback saves are temporary and cleaned up when no longer needed.
#### Manual saves
Created when the player saves and quits the game.
#### Hard difficulty saves
Each hard difficulty save has a session number assigned. The current value is stored in <u>user_settings.cfg</u>:
```xml
<Game 
  HardModeRunID = "0"
/>
```  
The value increments every newly started game session with the difficulty set to _hard_ and is used for on-death hard save files deletion.  

Hard mode saves have two types:
* **R**esume
  * Saves the player's progress but is subject to deletion on hard difficulty death.
* **C**heckpoints
  * Saves the player's progress and is immune to deletion.  

***************************************************
# Updated Enemies
**Keyword(s):** Game, Gameplay, AI, Fix

## Impact
* Enemies may appear smarter and more conscious to players.
* Players should come across less bugs related to enemies.
* Modders receive additional tools to control and customize AI.

## Info

Know that a relevant number of new systems and enemy logic may [be locked behind the new _hard_ difficulty setting](#hard-enemies) to preserve their signature identity on standard game modes.

### Agitation system
A configurable system, by default limited to hard difficulty (customizable through ```AgitationMinDifficulty``` type variable). Enemies get more agitated from certain game events then calm down over time (```AgitationDecreaseSpeed```). As an enemy gets more agitated and frustrated it becomes more agressive, unpredictable, and dangerous altering its gameplay variables in real time.

Triggers: 
* gets hurt, 
* misses an attack, 
* loses player after hunting, 
* several distractions at once, 
* fails investigation, 
* can't reach the player, 
* forced to break down a door.

By how much these events increase agitation is configurable through ```AgitationAdd[event name]``` type variables:
* ```AgitationAddTookHit```, ```AgitationAddFailedInvestigation```, ```AgitationAddSeveralDistractions```, ```AgitationAddCantReachPlayer```, ```AgitationAddLostPlayerAfterHunt```, ```AgitationAddMissedAttack```, ```AgitationAddHadToBreakDoor```.

What exactly increased agitation does is configured via:
* ```AgitationMaxFOVMul```, ```AgitationMaxMoveSpeedMul```, ```AgitationMaxPlayerSoundReactionDelayMul```, ```AgitationMaxAlertToHuntDistanceDiv```,
```AgitationMaxAlertRunTowardsToHuntLimitDiv```, ```AgitationMaxAlertToInstantHuntDistanceMul```, ```AgitationMaxAlertPathUpdateIntervalDiv```, ```AgitationMaxLongAttackDistanceMul```,
```AgitationMaxNormalAttackDistanceMul```, ```AgitationMaxHuntLostPlayerAdditionalTimeMul```, ```AgitationMaxSearchEnterDelayDiv```,
```AgitationMaxHuntPauseMoveToPlayerDistanceDiv```.

Modders can add and set agitation by force using new [script functions](#new-script-functions).

### More specific detection
Introduced additions to what is taken into consideration when calculating enemy's sight range. This includes whether the player is leaning, ducking (crouched *and* staring into the ground), insane, the vertical position of the player relative the enemy's eyes, and whether the enemy is stared at.

### Enemy memory
Enemies were given the ability to remember, prioritize, and use several places they saw the player at in the past for more sophisticated searches.  

Modders can manage enemy memory through a new [script function](#new-script-functions).

### Backtracking
Closely tied to [enemy memory](#enemy-memory). Grunts can choose to backtrack the places they remember seeing the player at, this includes making the decision of _how far to backtrack_.

### Player tracking
When the player is sufficiently low on health, they leave an invisible trail by [bleeding](#hard-bleeding). Grunts can follow that trail during searches.

### Advanced investigation
Grunts can differentiate between investigating sounds, light sources, and objects while handling and prioritizing several competing distractions at once.

### Dynamic startle
Grunts no longer have to play the _Notice_ animation and sound if whatever would normally prompt those actions happens in their field of view / in front of them.

### Repositioning
Added a _reposition_ state implementation that Grunts can enter if it understands it's stuck on something. Configurable _type variables_ include:
* ```MaxStuckPatrol```, ```MaxStuckInvestigate```, ```MaxStuckAlert```, ```MaxStuckSearch```, ```MaxStuckHunt```, ```MaxStuckReposition```, ```MaxStuckLongAttack```
  * These tell the enemy when it is stuck in each state.
* ```RepositionOffset```, ```RepositionBehindNodeRadius```, ```RepositionAroundPlayerNodeRadius```, ```RepositionStuckRetryChance```, ```HuntWanderMaxRetryCount```, ```StuckMaxRetryCount```.
  * These control the actual _repositioning_. An action the enemy does to get out of the _stuck_ situation.  

Generally, a reposition attempt will show the enemy taking a step back, and trying to reach their goal from another angle.

### Door handling
Grunt enemies will avoid breaking unbreakable doors or doors that appear sufficiently opened to squeeze through. Grunt enemy types can also kick doors open if the door hinge open direction allows it.

### Head tracking
Enemies will now physically turn their heads towards their path, heard sound, or the player.  

Modders can force an enemy to look at a point in 3D space through new [script functions](#new-script-functions), overriding automatic interests to look at.

Do note that this feature requires a proper set up inside the enemy's .ENT file.

### Distraction awareness
If the player throws an object to distract a Grunt in a specific way, the enemy can understand from where the object was thrown and investigate that instead. Tuned by ```LastInteractedPropMaxDistance``` which defines the maximum distance from a heard sound to the player's last interacted prop.

### Light detection
Enemies have the ability to notice sudden changes in light brightness near them, like candles being lit, or player taking out their lantern.

### Object detection
Enemies can become suspicious when they see an object held by the player, even if the player themselves is not directly visible. Put simply, player visibility now also extends to the object their holding.

### Player collision handling
Players can no longer stand _on_ an enemy.

### Enemy glow
Enemy glow now behaves differently per difficulty. 
| Difficulty | Glow |
|--|--|
|Easy|Always glows, slightly weaknes with distance.|
|Normal|Stronger glow in darkness, weaker in light. Fades out with distance|
|Hard|No enemy glow.|

### Gameplay visibility
Enemies no longer count as _visible gameplay-wise_ unless:
* their [glow](#enemy-glow-1) is sufficiently visible,
* they are exposed by fog, or unless
* they are _not_ in darkness.

This affects _enemy sanity drain_ when looking at them, and the _automatic radial blur_ post effect visibility. The reason behind this change is that originally, the automatic radial blur post effect could expose a normally hidden enemy and drain player's sanity unfairly.

### State management
Modders can more freely control enemy variables. This includes disabling auto-removal when the enemy reaches the end of path, when they get too far, or when the player leaves the map. Modders can also control whether an enemy will play music, terror sound, or the _enabled_ sound.

### Extended debug
Modders can see the enemy's character body _step-climbing_ debug, _memory spheres_ for enemy memory, more precise detection range visualization, enemy-to-door directions, and printed information like the current [agitation](#agitation-system), or what type of sound the enemy heard.

### Implemented patrol animation
The original ```AddEnemyPatrolNode(...)``` script function contains a string parameter for animation, however that functionality did not exist.  

Now modders can fill out that parameter with any animation name from the enemy's set up animations in its .ENT file. Once the enemy reaches the node, that animation will get played.

Note that the animation lenght is not subtracted from the defined wait time at the node. So the final wait time at the node is equal to _defined wait time_ **plus** _lenght of the defined animation_.

### Fixed sight range bug
An enemy's sight range will no longer infinitely increase when the player's lantern is lit.

### Fixed break door state omniscience bug
Previously the enemy gained 360-degree vision when breaking doors. This allowed it to spot the player instantly when starting to break doors. - Fixed.

### Fixed flinching
Players can make the enemy flinch (hurt them), more consistently.

### Enemy sound data
Sounds the enemies are able to hear are, and always were, defined inside the <u>game directory/sounds/**EnemySounds.dat**</u> file. Now, the file supports an additional attribute ```minDifficulty``` that defines what the difficulty _must—at least—be_ for the enemy to be able to hear this sound.  

Examples:  
**01. Impact sounds heard on easy, normal, hard.**
```xml
<ENEMYSOUNDS>
	<Sound 
		name			= "sounds/impact/"
		minDifficulty 	= "easy"
	/>
</ENEMYSOUNDS>
```
**02. Impact sounds heard on normal and hard.**
```xml
<ENEMYSOUNDS>
	<Sound 
		name			= "sounds/impact/"
		minDifficulty 	= "normal"
	/>
</ENEMYSOUNDS>
```
**03. Impact sounds heard on hard only.**
```xml
<ENEMYSOUNDS>
	<Sound 
		name			= "sounds/impact/"
		minDifficulty 	= "hard"
	/>
</ENEMYSOUNDS>
```

### Alternative notice sound
A new _type variable_ ```NoticeSoundLong``` for Grunts defines an alternative enemy notice sound to be played when the enemy investigates something other than sound (i.e., when it investigates a light source, or an object held by the player).

### Restored search variables
The unused ```PlayerSearchMinDistMul``` and ```PlayerSearchMaxDistMul``` enemy type variables are now utilized to help determine node min. and max. search distances from a remembered played position during searches.

### Food selection
* Fixed a potentially problematic comparison of enemy's _world space_ and the food's _local space_ positions.
* If the food prop is multi-bodied, it is now evaluated based on the body with the largest bounding volume instead of the first body.

***************************************************
# Revamped Input Icon Rendering 
**Keyword(s):** Game, Accessibility, UI

## Impact
* Players can enjoy a substantial improvement in inline input icon rendering.
* Players can see input hinting in more places during gameplay including *the journal, the inventory, emotions stones, chests, pre-menu,* and *the loading screen*.
* Players will only see _relevant_ input type icons rendered.
  * I.e., _gamepad_ players won't see _keyboard_ and _mouse_ icons and vice versa. 

## Info
* Input inline icons are now properly rendered.
* All input types render icons.
* Input icons no longer overlap with text.
* Different input types are no longer render all at the same time.

### Icons rendering
Icon rendering is now properly routed through the text rendering code. This allows the icons to be rendered neatly among written text and scale with it.

Change of input is now registered immediatelly. Switching from keyboard to gamepad will update the icons immediatelly in most cases.

### Added mouse icons
Hints for mouse input use proper icons. Loaded from <u>game directory/gui/**mouse**</u>.  
Icons: *left mouse button, middle mouse button, move action, wheel down action, wheel up action.*

### Added keyboard icons
Hints for keyboard input use proper icons. Special keys are loaded from <u>game directory/gui/**keyboard**</u>.  
Examples: *arrows, backspace, space, capslock, shift, tab...*  
Standard letters use a blank key icon with the letter drawn over.

### Added alternative gamepad icons
A secondary set of gamepad icons is now loaded from <u>game directory/gui/gamepad/**alt**</u>.

***************************************************
# User Interface Scaling
**Keyword(s):** Editors, Game, Accessibility, UI

## Impact
* User interface has a controllable scale.
* Game user interface will be sharper in most cases.

## Info
When creating skins through ```cGui``` using ```CreateSkin()``` a new float arguement, defaulting to ```1.0```, ```afScale``` controls the scale of skin elements. This value can then be accessed through ```GetScale()``` from within the ```cGuiSkin``` class. Inside the ```cGuiSkin``` class, the value merely controls scaling individual skin elements, implementations must still manually use the set up _skin scale_ to create gui widgets with size and position scaled based on this value.  

### Scalable skin attributes
Skin _(.SKIN file)_ attributes read a new boolean variable ```scalable```. If ```true```, that value gets scaled by the set ```cGuiSkin``` scale. Can be omitted. Example:
```xml
<Attribute type="WindowButtonSize" value="20" scalable="true"/> 
```

### Editors UI Scaling
Introduced an _UI Scaling_ options in the _General_ tab for the user to define the desired user interface scaling from 50% to 200%.  
* Touched up every UI creation code for widgets to be positioned and scaled based on this setting.

### Game UI Scaling
An automatic value scaled by the current render resolution. Higher resolution increases scaling, while smaller nears the original 1.0 scale.  
 * Scaled _size_ and _position_ values in the creation code of all widgets for the game UI that uses a GUI skin (mostly limited to the _main menu_, and _debug window_).

### Game HUD Scaling
Game HUD now renders onto a 4K canvas instead of a 800×600 resolution canvas. This enables the game to load higher resolution GUI/HUD graphics (roughly 4.3 times sharper).

Normally, the original 800×600 virtual size meant _upscaling_ (streching lower resolution virtual canvas onto a higher resolution screens), whereas using a 4K canvas means either keeping the size or _downscaling_ for lower resolution screens which is usually preferable.

For compatibility, a new <u>main_settings.cfg</u> variable is introduced:
```xml
<HeadUpDisplay
  SkipLegacy = "false"    
/>
```
```SkipLegacy``` forces the original 800x600 vritual size and logic back on. It also makes the game load all graphics from their respective <u>/legacy</u> subfolders containing original, lower-resolution graphics.  
Importantly, since all configuration values are different for all widgets and font positions and scales, this variable is, by default, set to ```false```—should any _full conversions_ alter the their values in the original 800x600 space.  

***************************************************
# Updated Color Picker
**Keyword(s):** Editors, Accessibility, UI

## Impact
* Handles HDR values.
* Possible to manually input vector colors.
* Fixed and improved alpha value visualization.

## Info
### HDR Handling
The color picker now displays and allows selecting any color values up to 10x the original intensity. The preview is tone mapped and compressed so the most usable 0.0 - 1.0 values take up a significant portion of the preview.

HEX still functions but gets disabled when the user selects value ouside of the standard range.

### Manual vector input
Modders can now manually write in values into the _VEC_ text box. For example: ```0.672,0.493,0.493,0```, ```1,1,1,1```, ```10,9.5,8.54,0.1```

### Alpha visualization
The alpha checkerboard graphic no longer requires a dedicated texture and is generated inside the engine instead. Square color previews are split in half: the top left half shows the color value, the bottom right half represents alpha by how visible the checkerboard texture is. 

This extends to the color inputs (tiny color preview buttons that bring up the color picker), and _recent colors_.

### Tabbable inputs
Using _Tab_ for navigation is now supported across the color picker's inputs.

***************************************************
# Shapes to Body Attachment
**Keyword(s):** Editors, Modding

## Impact
* Modders can now attach _shapes_ to _bodies_.

## Info
_Shapes_ are now listed in the _Attach_ window _(Outline/Edit Attachments/Attach)_ and shown as a button toggle in the _Attachment_ tab for bodies. Both paths allow attaching _shapes_ to _bodies_ without having to first destroy the body then creating it anew with the shapes selected.

To detach shapes from bodies, either select the shape from the _Outline_ window, or the _Shapes_ filter in _Select Object Type_ widget. When selected, in the _Shape_ tab, click **_Detach from body_**.  

**Known issue:** deselecting an attached shape from the body inside the _Attach_ window does not detach the shape.

***************************************************
# Open Folder Menu Option
**Keyword(s):** Editors, Accessibility, Modding

## Impact
* Modders can easily locate the project file they are editing in the editors.

## Info
A new _Open folder_ option inside the _main menu_ (File → Open folder) opens the folder inside the explorer that contains the currently opened file in the editor.

***************************************************
# Project/Mod Creator
**Keyword(s):** Editors, Accessibility, Modding, UI

## Impact
* Modders can create directories and necessary files for custom stories and full conversions quickly through the level editor.

## Info
A new main menu option _Create → New Project_ can now create project directories and files. Once the _Project Creator_ window is opened, everything inside is generated by a configuration file <u>ProjectSettings.cfg</u> (<u>game directory/shared/**ProjectSettings.cfg**</u>).

### Project templates
To create a project template, define a ```ProjectTemplate``` element with ```Type```, ```Label```, and ```Path``` variables:
```xml
<ProjectTemplate
    Type="CustomStory"
    Label="Custom Story"
    Path="custom_stories/${Title}">
</ProjectTemplate>
```

### Project inputs
Now it's possible to create inputs using the ```Inputs``` element. Inputs can be ```String``` and ```Bool``` defined by their own elements. An input has an ```ID``` variable to be identified by. Variables ```Label```, ```Description```, and ```Default``` only set up the Project Creator window inputs. Example:

```xml
<Inputs>
  <String
    ID="Title"
    Label="Title"
    Default="My Custom Story"
    Required="true"
  />

  <String
    ID="Author"
    Label="Author"
    Description="Who to credit for the creation of this custom story."
    Default="Myself"
  />
</Inputs>
```

We can control variations for project file and directory requirements using a boolean input, example:

```xml
<Bool
  ID="FullConversion"
  Label="Full Conversion"
  Description="Toggle between a classic custom story and a full conversion."
  Default="false"
/>
```
then:
```xml
<FileSelection
  Input="FullConversion"
  False="CustomStoryFiles"
  True="FullConversionFiles"
/>

<DirectorySelection
  Input="FullConversion"
  False="CustomStoryDirs"
  True="FullConversionDirs"
/>
```

Now if the variable with ID ```"FullConversion"``` is equal to ```True``` we use ```"FullConversionFiles"``` and ```"FullConversionDirs"```, otherwise ```"CustomStoryFiles"``` and ```"CustomStoryDirs"```.  

### Project directories
When it comes to creation of directories we simply define the directories:
```xml
<CustomStoryDirs> <!-- same for FullConversionDirs with additional directories -->
  <Directory Path="billboards"/>
  <Directory Path="entities"/>
  <Directory Path="flashbacks"/>
  <Directory Path="graphics"/>
  <Directory Path="lights"/>
  <Directory Path="maps"/>
  <Directory Path="music"/>
  <Directory Path="particles"/>
  <Directory Path="sounds"/>
  <Directory Path="static_objects"/>
  <Directory Path="textures"/>
</CustomStoryDirs>
```

### Project files
Files are not generated per se, we use templates _(.TPL files)_. These files can contain anything and can use our variables ID's from our ```Inputs``` elements. Example:
```xml
<!-- syntax: ${ID name} -->

<Variables
	GameName                    = "${Title}"
	AllowDifficultyLevels       = "${SupportsDifficultyLevels}"
	ShowLocalCustomStoriesOnly  = "true"
	AllowCustomStories          = "false"
/>
```

Once all necessary .TPL files are set up, we just simply copy them inside our newly created directories. This happens inside the chosen ```Files``` element using ```CopyFile```. ```Source``` points to our .TPL file, ```Destination``` to where it should be copied.

```xml
<CustomStoryFiles>
        <CopyFile 
            Source="shared/templates/settings_cs.tpl"
            Destination="custom_story_settings.cfg"
          />
</CustomStoryFiles>
```

Among the copied files can be something like: ``` Destination="maps/${MapName}.map"/> ```. Since .MAP is an editor-supported extention, the editor will attempt to open in automatically once detected.

***************************************************
# Automatic Script File
**Keyword(s):** Editors, Accessibility, Modding

## Impact
* Saving a new map automatically prepares a script file for it.

## Info
Using [templates](#project-files), the level editor copies a _map script file_ template from <u>game directory/shared/templates/**script_map.tpl**</u> and names it based on the newly created map file name (as is the requirement for .HPS files).

***************************************************
# Open Editor Options
**Keyword(s):** Editors, Accessibility, Modding, UI

## Impact
* Modders can open appropriate editors from within other editors.

## Info
_File text boxes_ that reference files other editors can edit automatically recieve a ```+``` button that opens that file in the appropriate editor. Example:
* The modder clicks on an entity inside their map. This entity's source file is, for example: <u>game directory/entities/**my_entity.ent**</u>. Inside the _General Tab_, next to the _Entity File_ text box past the ```...``` button, now appears a ```+``` button. Clicking it opens the *Entity Editor* with the <u>my_entity.ent</u> loaded.
  * This works for text boxes referencing _.mat, .ps, and .ent_ files, opening the _Material, Particle,_ and _Entity_ editor respectively.

Additionally, a new main menu option '_Create_' can contain '_New Entity_', '_New Material_', and/or '_New Particle System_' that open the corresponding editor with a blank project.

***************************************************
# Save Folder Creation
**Keyword(s):** Editors, Accessibility, UI

## Impact
* Users can create new folders, via the new '_new folder_' button, when saving files inside the editors.

***************************************************
# Fixed Sepia Post Effect Save/Load State
**Keyword(s):** Fix, Game, Rendering

## Impact
* Loading a save with an active sepia effect properly restores its visuals.

## Info
Serialization of the ```amount``` for the sepia effect was already present; however, ```ToEffectHandler``` did not apply it to the renderer.

***************************************************
# Fixed Jarring Crouch Transition
**Keyword(s):** Fix, Game, Gameplay

## Impact
* Crouching while moving will no longer visibly teleport the camera.

## Info
On-crouch, the player camera snaps to another, smaller, character body cylinder shape. However, presumably by mistake, smoothing was incorrectly **not enabled** for this operation.

***************************************************
# Fixed Missing Maximum Leave Linear Speed Implementation for Interact Grab State
**Keyword(s):** Fix, Game, Gameplay

## Impact
* Grab objects can no longer be _'flinged'_.

## Info
The variable ```mfMaxLeaveLinearSpeed``` is already loaded for grab objects but remained unused. This made it possible for a released _grab_ object to exit the interaction with ordinarily impossible-to-reach and, sometimes, game-breaking speeds.

***************************************************
# Fixed Missing Move Speed Multipliers in Interact Push State
**Keyword(s):** Fix, Game, Gameplay

## Impact
* The speed at which objects are pushed is affected by how fast the player is allowed to move at that moment.

## Info
The original behavior allowed to intentionally increase movement speed by pushing an object. Only the maximum pushing speed changes not the actual pushing force. This ensures there is no loss of push power as movement multiplier decreases. 

***************************************************
# Fixed Missing Prop Particle System Property Loading
**Keyword(s):** Fix, Game, Rendering

## Impact
* Particle systems child to props now retain custom color and fade properties.

## Info
Previously, particle systems attached to props, such as lamps, would lose the custom color and fade properties assigned to them in the Entity Editor when the lamp prop was initialized as _unlit_ then subsequently lit by the player or script.  

The internal prop ```SetEffectsActive(...)``` and ```SetupEffectData(...)``` functions now contain the appropriate loading logic.

***************************************************
# Fixed Unwanted Surface Effects for Liquid Areas 
**Keyword(s):** Fix, Game, Gameplay

## Impact
* Modders gain control over what bodies create splashes colliding with water.

## Info
Liquid areas were missing a check verifying if a body's material allows surface effects. This originally resulted in situations where bodies with a material that had surface effects disabled created splashes colliding with a liquid surface, while the same bodies would _intentionally_ **not** create comparable surface effects for something like collisions with a dirt ground.

The engine also reads a new Liquid area boolean variable, ```UseImpactParticles```. If ```false```, the Liquid area will globally disable impact particles. Useful for smaller puddles where such effects are not visually justified.

***************************************************
# Fixed Ignored Mouse Inputs at Low Sensitivity
**Keyword(s):** Fix, Game, Accessibility

## Impact
* Players can use lower sensitivity settings without sacrificing precision.

## Info
Switched from integers to floats in all mouse-input handling code.

***************************************************
# Fixed 'Stop Player Spawn Particle System' Function
**Keyword(s):** Fix, Misc, Scripting, Modding, Game

## Impact
* Modders can now utilize ```StopPlayerSpawnPS()``` as it properly stops the player spawning particles.

***************************************************
# Fixed 'Insanity Event Is Active' Function
**Keyword(s):** Fix, Misc, Scripting, Modding, Game

## Impact
* Modders can now utilize ```InsanityEventIsActive()``` as it properly returns a boolean.

***************************************************
# Fixed Render Particle Systems and Lights Setting
**Keyword(s):** Fix, Editors, Rendering

## Impact
* Toggling _Render Particle Systems_ to ```false``` now also stops rendering child particle systems.
* Toggling _Render Lights_ to ```false``` now also stops rendering child lights.

## Info
Originally, these two settings did not affect PS's and lights that were children to another entity. Example of child PS's and lights would be a torch entity that has a fire and smoke particle system and casts a light.

***************************************************
# Fixed Light Source Hand Object Draw Lag
**Keyword(s):** Fix, Game, Resources

## Impact
* Drawing the lantern for the first time no longer noticeably stalls the game.

## Info
The _player hands_ class now preloads the light source model defined inside the .HO file and creates the complete mesh entity then hides it until it is needed.

***************************************************
# Fixed Dysfunctional Demo Screen
**Keyword(s):** Fix, Misc, Modding

## Impact
* Modders can setup and use the demo screen for their mod demos.

## Info
The demo screen is no longer bound to the demo version build of the game.

***************************************************
# Fixed Options Window Hints Focus Bug
**Keyword(s):** Fix, Game, UI

## Impact
* When a certain setting in the options window is focused (i.e. mouse is over) the lower hint will no longer prematurely disappear.

***************************************************
# Fixed Custom Crosshairs
**Keyword(s):** Fix, Misc, Game, Modding

## Impact
* Custom crosshairs for entities set by modders now survive saving and loading.
* Modders can set custom crosshairs to more types of entities.

## Info
_Setting a custom crosshair_ in this context references the ```SetEntityCustomFocusCrossHair(...)``` function.  

Previously, once a custom crosshair was set, the value was not serialized. This meant that the custom crosshair was lost and reset back to the original crosshair once a save game was loaded.

_Level Doors, Wheels, Swing Doors, Oil Barrels, Multi-Sliders, Move Objects, Levers, Lamps, Items, Chests, Emotion Stones, Buttons, Ladder Areas, Examine Areas, and Sign Areas_ now support Custom Crosshairs.

***************************************************
# Fixed Slime Types
**Keyword(s):** Fix, Misc, Game

## Impact
* Modders can specify multiple slime types for Slime areas.

## Info
The level editor saved the chosen type under the variable ```mlSlimeType``` but the game loaded a ```SlimeType``` variable. Using a custom slime type therefore resolved to type ```0```.

***************************************************
# Fixed Potential Map Load Crash
**Keyword(s):** Fix, Misc, Game

## Impact
* The game now prevents an incorrect path construction used for loading a map when the specified filename already contains a path.

***************************************************
# Swing Doors
**Keyword(s):** Fix, Game, Gameplay

## Impact
* Swing doors now differentiate between the main and secondary joints.
  * Modders can use additional hinge joints in their door .ENT's without worrying about breaking swing door logic.
* Swing doors can handle getting stuck when closing.
* Replaced the simple binary system with separate, '_open_', '_closed_', and '_closing_' states.
* Replaced the forced physics hinge restriction used to auto-close doors with, with properly applied torque.
* Doors no longer auto-close simply by being in the 10-degree threshold and differentiate between getting closed and getting opened within that limit.
  * Doors also differentiate between auto-closing automatically and auto-closing via scripts.
* Possible to set a swing door's open amount.
  * Modders can use the new ```SetSwingDoorOpenAmount(string &in asName, float afOpenAmount)``` function.
* Swing door breakage event now receives the broker's 3D position.
  * Additionally, broken door placement uses the prop's _main body_.
* Closing sound plays when closed physically, not internally.
* Interacting with swing doors redirects the interaction from secondary door components to the main body.
  * Interact logic understands simple doors, complex doors, and closets.
  * Prevents secondary hinge joints from incorrectly becoming the main door hinge during interactions

***************************************************
# Level Doors
**Keyword(s):** Fix, Game, Gameplay

## Impact
* Players no longer experience full game crashes when interacting with level doors leading nowhere.
* Players enter the level door quicker if in an active chase.
* Added some additional transition effects.
* Fixed a bug that allowed leaving maps on map load via level doors.

## Info

### Missing map crash
Interacting with level doors with no map assigned, the game throws a fatal error. This appears to be intentional; however, from the player's perspective this meant getting a full game crash because a developer either forgot to assign a map to a level door prop, or set it locked.

Errors are still possible if: the level door _does_ lead to a map but the .MAP file does not exist, or it does exist but couldn't be found, or if it's corrupted in some way.

### Interaction effects
* Interacting with a level door that prompts a map load renders a subtle _radial blur_ post effect and slightly zooms in.
  * To be exact, this affects all means to change a map.
* If chased, the transition to a load screen is roughly 40% quicker.

### Map load interaction fix
Originally, it was possible to instantly—on map load—interact with level door props. This allowed to leave the currently loaded map immediatelly before it managed to finish initializing certain aspects of the game, such as placing the player character on the intended ```PlayerStart``` area.  

An internal timer now disallows interactions for a short moment after loading into a map.

***************************************************
# Fixed Flashback Skipping
**Keyword(s):** Fix, Game, Gameplay

## Impact
* Players are now unable to accidentally skip flashbacks by exiting the game when one is playing.

## Info
Previously, when a flashback was playing and the game was quit, the voice currently playing was lost and therefore skipped. While for speedrunners this proved useful, for casual players this could mean skipping a flashback line which can no longer be replayed.  

### Flashback saves
Everytime a Flashback area is entered, a _flashback save_ is created right before that flashback starts. Quitting the game and reloading puts the player back at the exact point of the flashback's start.

### Intentional skipping
Instead of exploiting quitting and saving the game to skips flashbacks, the game now offers a [pause menu option](#flashback-skip).

***************************************************
# Fixed Outdated Custom Story Images
**Keyword(s):** Fix, Game, UI

## Impact
* The _custom stories window_ will no longer display the previously selected custom story's art if the current one is lacking its own.

***************************************************
# Fixed Axis Particle Spinning
**Keyword(s):** Misc, Fix, Modding

## Impact
* Particles of type _Axis_ no longer ignore the ```Use Particle Spinning``` setting.
  
***************************************************
# Fixed Death Particles
**Keyword(s):** Misc, Fix, Modding
  
## Impact
* Modders can assign _death particles systems_ to emitters that spawn after a particle of that emitter dies.

## Info
The feature is activated using the particle editor's 'Death Particle System' input under the _Life_ tab. This input already existed, it just did nothing.

* For performance reasons, there is a limit of around 30 death particle systems per second per emitter, and an approximate 90 death particle systems spawned per second globally.  
* Death particle systems inherit the color and properties of the parent particle system.

***************************************************
# Fixed Particle Physics Crash
**Keyword(s):** Fix, Modding, Editors

## Impact
* Modders can now place particle systems with colliding particles in maps.

## Info
The actual physics and collision code was already written, however, enabling the feature and trying to place such particle system inside the level editor would cause a crash. Not anymore.

As a bonus, setting _Max. Collisions_ inside the particle editor to ```-1.0``` now disables the collision limit and the particles will 'live' for their timed life duration.

Players can still [disable the feature](#transparency-quality) to save performance.

***************************************************
# Fixed Incorrectly Rendered Materials on Particles
**Keyword(s):** Fix, Rendering

## Impact
* Particles can now use normal maps.

## Info
Originally, a particle with a ```soliddiffuse``` material that had an ```NMap``` texture unit assigned, incorrectly rendered fully black.

***************************************************
# Fixed Potential Buffer Overflow
**Keyword(s):** Fix, Rendering, Engine

## Impact
* Rendering large amounts of lines has a lower chance of crashing the game.

## Info
The engine originally allocated space for about 20,000 vertices/indices. That limit could be exceeded as the number was not resized.  

The initial capacity is now 100,000 and can dynamically double if needed. The crash is explicitely '_lower chance_' as the resizing itself introduces a theoretical chance for an integer overflow.

***************************************************
# Fixed Planes Shadow Preview
**Keyword(s):** Fix, Misc, Editors, Rendering

## Impact
* Primitive planes are now able to cast shadows inside the level editor.

***************************************************
# Fixed Dysfunctional Shadows Affect Static/Dynamic Selection
**Keyword(s):** Fix, Editors, Game, Rendering

## Impact
* Modders can select what types of objects casts shadows from a specific spot light.

## Info
Fixed a typo that made the _Shadows affect static_ and _Shadows affect dynamic_ malfunction.

What remains an issue is in-editor visualization. Because editors treat everything as 'dynamic' for editing purposes, the settings aren't reflected properly. Therefore this feature now works in the game, but is not properly shown when mapping.

***************************************************
# Fixed Water Planes and Transparents Rendered in Fog Areas
**Keyword(s):** Fix, Misc, Engine, Rendering

## Impact
* Improved how water and transparent objects blend into the fog surrounding them.

## Info
Previously, water and transparent objects were shaded by global fog only while _Fog areas_ contolled the opacity. Now, their shaders receive information about a selected fog area too, including color, distance, and falloff properties.

***************************************************
# Fixed Planes Parallax Rendering
**Keyword(s):** Fix, Misc, Editors, Rendering

## Impact
* Primitive planes using materials with the _Height_ texture unit assigned now render relief parallax correctly.

***************************************************
# Fixed Affect Billboards Variable
**Keyword(s):** Fix, Editors, Rendering

## Impact
* Unlit lamps will no longer render their billboards inside the level editor.

## Info
When the ```AffectBillboardsVar``` variable is tied to a boolean _instance variable_ it can control whether billboards will be rendered. In the case of _lamp props_ from the game, tying the ```Lit``` instance variable to ```AffectBillboardsVar``` stops rendering billboards when the game _lamp_ prop is marked as un-lit (```Lit``` is equal to ```false```).

The ```AffectBillboardsVar``` variable was already read; the engine just never applied the visibility change to billboards.

***************************************************
# Fixed Extreme Focus Zoom
**Keyword(s):** Fix, Misc, Editors

## Impact
* Pressing ```F``` or using the _Focus_ function in editors no longer zooms in.

## Info
The orignal _Focus_ logic calculated and automatically set the zoom amount of the viewport camera to a value that ensured the object spans across the viewport. When focusing on smaller objects, this could alter the user's zoom level substantially.

The logic is now simplified and the object is centered on the screen with the current zoom kept.

***************************************************
# Fixed Numerical Text Box Bounds
**Keyword(s):** Misc, Editors, Fix

## Impact
* Numerical text boxes respect the lower and upper bounds set for them.
  * No longer possible to input numeric values higher or lower than the numeric text box allows.

***************************************************
# Fixed Decal Material Change
**Keyword(s):** Misc, Fix, Editors, Modding

## Impact
* It is now possible to change a decal's material after it was placed in the world.

***************************************************
# Changed Random Color Generation
**Keyword(s):** Misc

## Impact
* Random color generation is now more predictable.

## Info
Used in the particle editor. Under the _Color_ tab, two variables ```Min. Color``` and ```Max. Color``` define two separate colors for color randomization used in particle rendering.  

Previously, each channel would get randomized independently. Example: a black ```Min. Color``` and white ```Max. Color``` could theoretically produce, for example, a saturated orange color. Now, inputing black for ```Min. Color``` and white ```Max. Color``` produces random shades of gray instead.

***************************************************
# Non-LT Cam Grid Stick
**Keyword(s):** Misc, Editors

## Impact
* When _**not** locked to grid_, the _grid height_ now automatically follows the _camera target position height_.

***************************************************
# 'Run' Main Menu Item
**Keyword(s):** Debugging, Editors, Modding, UI

## Impact
* Modders can quickly test maps and edit scripts from within the level editor.

## Info
### Start map item
Clicking 'Start Map' ```F5``` launches a new game instance with the currently loaded map inside the level editor already loading in the game with [developer mode](#developer-mode) on.

### View map item
Clicking 'View Map' ```F1``` opens the currently loaded map inside the level editor inside the _Map Viewer_.

### Edit script item
Clicking 'Edit Script' ```F3``` finds the .HPS script file associated to the currently loaded map inside the level editor and opens it inside the application assigned by the operating system for editing.

***************************************************
# New Editor Shortcuts
**Keyword(s):** Editors, Accessibility, UI

## Impact
* Potential for productivity increase for modders willing to learn new shortcuts.

## Info
* ```CTRL + N``` creates a new project.
* ```CTRL + O``` opens the 'load file' window.
* ```CTRL + 1``` → ```CTRL + 9``` loads recent files.
* ```CTRL + S``` saves.
* ```SHIFT + S``` saves as.
* ```ESC```, ```ALT + F4``` exits.
* ```;``` open editor options.
* ```Y``` cycles grid orientations.
* ```R``` toggles grid snap.
* ```A``` cycles viewport lights visibility.
* ```T``` toggles _snap to grid_.
* ```G``` toggles grid visibility.

### Multiselect
* ```TAB``` cycles between _All_ and _Multiselect_ options for the _Select Object Type_ widget.

### Decal rotation
* ```CTRL + Q``` and ```CTRL + W``` rotates a decal counter-clockwise and clockwise respectively.

### Selection & Deselect
* Clicking the ```RIGHT MOUSE BUTTON``` switches to the _select_ edit mode. Clicking again switches back to the previous _edit mode_.
* Clicking the ```RIGHT MOUSE BUTTON``` when objects are selected deselects them all.

### Running
* Pressing ```F5``` in the level editor [starts the current map in the game](#start-map-item).
* Pressing ```F1``` in the level editor [starts the current map in the map viewer](#view-map-item).
* Pressing ```F3``` in the level editor [opens the script file associated to the current map](#edit-script-item).

### Grid height
When _locked to grid_, holding ```CTRL``` and ```SCROLLING UP``` or ```SCROLLING DOWN``` moves the grid up or down respectively. The 
amount by which it moves is tied to the grid's _Grid Size_.

### Entity Editor
* ```CTRL + I``` imports mesh.
* ```CTRL + F``` opens the _outline_ window.
* ```CTRL + TAB``` opens the _user defined variables_ window.
* ```SHIFT + A``` opens the _animations_ window.
* ```CTRL + SPACE``` toggles the _test_ window.

### Level Editor
* ```CTRL + I``` imports objects.
* ```SHIFT + I``` exports objects.
* ```SHIFT + L``` opens _level settings_ window.

### Particle Editor
* ```1```, ```2```, and ```3``` toggle background colors.
* ```F``` toggles floor.
* ```W``` toggles walls.
* ```CTRL + R``` resets camera back to the center of the world.

### List Item Selection
Pressing ```ENTER``` now _activates_ a selected item in _List Box_ widgets. For example, pressing enter will now initiate the _load_ action when a file is selected inside a list box.

***************************************************
# Updated Object Browser
**Keyword(s):** Editors, UI, Accessibility, Modding

## Impact
* Modders can search for entites and static objects by name.
* Thumbnails and information are now incorporated into the list.
* Expandable categories.

## Info
### String search
Modders can now input strings into the _Entities_ and _Static Objects_ object browser dropdown widgets. When a string is searched for, a new list of objects is compiled with names containing the searched-for string.
* As an addition, the ```cEditorWindowLoaderStatus``` window now works and will appear when indices are created for the first time.

### Inline thumbnails & info
The [updated list box widget](#touched-up-list-boxes) now allows item images: instead of separate object thumbnail frame widget, each item in the list renders its own object thumbnail.
* As a bonus, the thumbnail rendering was updated too. Objects are now captured with less perspective distortion.

### Object paths
The [updated list box widget](#touched-up-list-boxes) now allows tooltips from items: hovering over an object now displays a tooltip writing out the object's directory.

### Expandable categories
Relevant to static objects. By default, the object browser list now shows collapsed categories (e.g., floor, pillar, stairs, pillar). Clicking on any of the categories expands the list and shows relevant static objects.
* Collapsed and expanded categories are symbolized with ```-``` and ```+``` symbols respectively.

***************************************************
# Touched up List Boxes
**Keyword(s):** Engine, UI

## Impact
* A hovered-over item inside a list box now draws a subtle highlight.
* List boxes now support drawing images.
* List boxes now support drawing checkboxes.
* List boxes now support rendering tool tips from their items.

***************************************************
# Text Box Math
**Keyword(s):** Editors, UI

## Impact
* Modders can write math equations into numerical text boxes that get evaluated when entered.

***************************************************
# Pre-creation Variables
**Keyword(s):** Editors, UI, Modding

## Impact
* Modders can pre-set some properties of entites and static objects before they are created.
* Consistent random scaling.

## Info
### New pre-creation variables
Very benefitial when the modder wants to place a substantial number of entities with a certain property enabled or disabled.  

It's now possible to toggle those properties before creation (before placement in the world) then place that object with a certain property already pre-set. Originally, the object would have to first be placed, selected, only then the desired property could be toggled.

**Pre-creation variables for both object types:**
| Entity:       | Static Object:  | 
|---------------|-----------------|
| Casts Shadows | Casts Shadows   |
| Static        | Collide         |

### Consistent scale pre-creation values
If all three X, Y, and Z values for randomized scale are equal the randomly chosen scale will be uniform.

**Example (uniform):** The end value for all ```XYZ``` axes will be the same, somewhere between ```0.9``` and ```1.2```.
| Axis  | Min. value  | Max value | 
|-------|-------------|-----------|
| X     | 0.9         | 1.2       |
| Y     | 0.9         | 1.2       |
| Z     | 0.9         | 1.2       |

**Example (non-uniform):** Each ```X```, ```Y```, and ```Z``` axis will receive a randomly chosen number based on their specific ```min.``` and ```max.``` values.
| Axis  | Min. value  | Max value | 
|-------|-------------|-----------|
| X     | 0.9         | 1.1       |
| Y     | 1.0         | 2.0       |
| Z     | 0.8         | 1.7       |

***************************************************
# Text Box Code Snippets
**Keyword(s):** Editors, UI, Accessibility, Modding

## Impact
* Modders can use the new '_COPY_' button to copy code snippets to clipboard next to relevant text boxes in the level editor.

## Info
Added a new attribute to ```string``` instance variables ```CodeSnippet```. When the editor recognizes this attribute, it automatically creates a 'COPY' button next to that input. Pressing that button copies the code snippet into the user's clipboard.

### Writing a code snippet
| Symbol    | Output                                        |
|-----------|-----------------------------------------------|
| ```[$]```       | Function name replaced by text box's contents |
| ```[#]```       | Entry name replaced by text box's contents    |
| ```[br]```      | New line                                      |
| ```[tab]```     | Tab                                           |
| ```[q]```       | Double quote (")                              |
| ```[amp]```     | Ampersand (&)                                 |
| ```[lesser]```  | Less than sign (<)                            |
| ```[greater]``` | Greater than sign (>)                         |

### Code snippet example
**Html:**
```xml
CodeSnippet="void [$](string [amp]in asInteractEntityName)[br]{[br][tab]//Do something on player interaction[br]}"
```
**Copied to clipboard:**
```angelscript
void YourFunctionName(string &in asInteractEntityName)
{
	//Do something on player interaction
}
```

Since we used ```[$]``` for the function name, and could simliarly use ```[#]``` for entry names, if the user would _first_ input a function name into the text box _then_ copied, ```[$]``` / ```[#]``` would get replaced by it.

Editor text box contents: ```ThisWasInputedInTheEditor```:
```angelscript
void ThisWasInputedInTheEditor(string &in asInteractEntityName)
{
	//Do something on player interaction
}
```

Both ```[$]``` and ```[#]``` are needed due to the default fallback. If the textbox is empty, ```[$]``` evaluates to ```YourFunctionName```. That would be innacurate for _language entries_, so ```[#]``` turns into ```YourEntryName```.

***************************************************
# Functional Windows Close Button
**Keyword(s):** Fix, Editors, Accessibility

## Impact
* Editors can bring up their _Exit_ dialogues by pressing the window's close button.

## Info
Done through ```SDL_WINDOWEVENT_CLOSE```.

***************************************************
# Static Object Colliders
**Keyword(s):** Editors, Physics

## Impact
* Modders have more explicit control over static object colliders.
* More forgiving material handling.
* Potentially better physics collisions.

## Info
### Character colliders
Modders can specify objects inside a model to be specifically _character colliders_. The special name ```_charcollider``` is already accepted; but now, when a mesh with such name exists inside the model, characters will only collide with ```charcolliders``` ignoring other collider types.

Charcolliders are ignored by non-character bodies which can have their own specific colliders using the ```_collider``` special name, or have no collider in which case they will collide with the main mesh of the model.

### Material handling
Colliders (meshes inside the model with special naming, such as ```_charcollider``` or ```_collider```) no longer need a material assigned. When no material is assigned it's physics material is automatically resolved from the first non-collider visual mesh of the model.

### Surface thickness
Models that lack dedicated colliders will have a specific newton physics engine feature enabled (```SurfaceThickness```) that expands the collision surface without affecting the visual mesh.

### Rare crash fix
Rarely, static objects with special collider meshes could cause a crash when their collision was disabled. - Fixed.

***************************************************
# Item Nodes
**Keyword(s):** Game, Gameplay, Modding

## Impact
* Introduces controlled item randomization.

## Info
Modders can now place _Item nodes_ into their maps. The ```cLuxMap``` class iterates all item nodes and item props and shuffles them around abiding to user defined rules in ```RandomizeItemPositions()```.

### Type selection and distance
Toggling the ```Consumable```, ```Puzzle```, and ```Journal``` booleans controls what types of items are allowed to be automatically—and randomly—placed at that node.  

For finer control, the float variables ```ConsumableMaxDist```, ```PuzzleMaxDist```, and ```JournalMaxDist``` allow to define the maximum distance an item is allowed to be from this specific item node to still be considered by this node.  

#### Randomizable item types
|Consumable |Journal| Puzzle  |
|-----------|-------|---------|
|```Health```     | ```Diary``` | ```Puzzle```  |
|```LampOil```    | ```Note```  |         |
|```Coins```      |       |         |
|```Sanity```     |       |         |
|```Tinderbox```  |       |         |

### Item fit check
Setting the ```FitCheck``` boolean to ```true``` forces an additional check for whether an eligible item physically fits when placed onto this specific item node without intersecting with surrounding bodies.  

If the first check should fail, the game tries rotating the item prop to 24 separate predetermined rotations.

### Minimum difficulty
Allows to control the minimum [difficulty](#difficulty-levels) required for the node to assign a random item to itself. Choosing _Hard_ will not randomly choose an item for this node on _Easy_ or _Normal_ but will on the _hard_ difficulty level.

### Entity randomization
Modders can input specific entity or specific entities (using commas or spaces, e.g., ```entity1, entity2, entity3``` that _do not even have to be items_ into the ```SpecificEntity``` string input.  

Entities in the list will disregard [distance and item category restrictions](#type-selection-and-distance) but can still be gated behind a minimum difficulty requirement or skipped for randomization if they don't pass the fit check, should it be enabled.

***************************************************
# Multiple Interact Callbacks
**Keyword(s):** Misc, Game, Modding

## Impact
* Modders can make a single entity run several callback functions on interaction.

## Info
Using the new script function ```AddEntityPlayerInteractCallback(...)``` modders can choose to _not_ overwrite existing entity interact callbacks. When one entity holds several interact callbacks, all run sequentially when interacted with.   

The orignal ```SetEntityPlayerInteractCallback(...)``` replaces all interact callbacks with itself.

***************************************************
# Planar Reflections Performance
**Keyword(s):** Engine, Rendering, Performance

## Impact
* Improved planar reflection performance at the cost of visual fidelity.

## Info
* Particle System are no longer rendered.
* Refraction effects are no longer rendered.
* Shadows are no longer blurred.
* Shadows use a lower resolution.

***************************************************
# UI Sounds
**Keyword(s):** Misc, UI, Sound

## Impact
* Menu UI interactions are able to produce sounds.

## Info
A new ```cLuxSoundHandler``` class now handles UI sounds. It loads the following variables:

```xml
<Main
  ...
  TopMenuLabelMouseEnterSound = "topmenu_hover.ogg"
  TopMenuLabelMouseClickSound = "topmenu_click.ogg"

  MenuMouseClickPositiveSound = "menu_positive.ogg"
  MenuMouseClickNegativeSound = "menu_negative.ogg"
  ...
/>
```
and
```xml
<Options		
  ...
  VolumeSliderChangeValueSound  = "ui_use_health"
/>
```

* ```TopMenuLabel...``` variables reference the sound played for the top menu.  
* ```MenuMouseClick...``` variables reference the sound played for general menu interactions.  
* ```VolumeSliderChangeValueSound``` variable references the volume slider sound.


***************************************************
# Field of View Details
**Keyword(s):** Misc, Game, Rendering

## Impact
* Crosshair icon size is now affected by field of view.
  * Higher FOV settings lower the rendered icon size.
* Player hands are now affected by the field of view.
  * Higher FOV settings move the hand back to avoid clipping.

***************************************************
# Enhanced Chest and Coins
**Keyword(s):** Misc, Modding, Gameplay, UI

## Impact
* Players' coins can be modified with new [script functions](#new-script-functions).
* Players can see dynamic button prompts.
* Modders can change many new customizable variables.
* Modders can force a yes/no chest message overlay.
* Expanded localization inside language files.

## Info

### Script coin management
Added [new script functions](#new-script-functions) to handle player's coins amount.

### Inventory coins widget
For players to see their current amount of held coins, modders can enable the [inventory coin widget](#optional-coins-widget) for their _full conversions_.

### Removed magic numbers
Replaced hard-coded UI values with customizable variables inside the <u>menu.cfg</u> file:

```xml
<Messages
	ChestFont								= "game_messages.fnt"
	ChestFontSize							= "72 72"
	ChestFontAlign							= "Center"
	ChestRowWordWrap						= "3120"
	ChestTextPos							= "1920 720"
	ChestTextColor							= "1 1 1 1"
	ChestChoiceFont							= "journal_text.fnt"
	ChestTextChoiceColor					= "1.0 1.0 0.88 1.0"
	ChestTextChoicePos						= "1620 1440"
	ChestTextChoiceSeparation				= "600 0"
	ChestTextChoiceFontSize					= "72 72"
	ChestTextButtonsFontSize				= "72 72"
	ChestButtonFont							= "loadscreen_text.fnt"
	ChestTextButtonColor					= "1.0 1.0 0.88 1.0"
/>
```

### Expanded localization
Introduced additional language entries for chest messages:
```xml
<CATEGORY Name="Game">
  <Entry Name="Chest_Locked">Locked. Costs # Thalers to open.</Entry>
  <Entry Name="Chest_Cost">This chest requires # thaler to be opened.</Entry>
  <Entry Name="Chest_Requirement">Current thaler: #</Entry>
  <Entry Name="Chest_Yes">Proceed</Entry>
  <Entry Name="Chest_No">Cancel</Entry>
  <Entry Name="Chest_Continue">Press any button to continue...</Entry>
</CATEGORY>
```
The ```#``` symbol will be replaced by the current player's _coins amount_ by the game.

### Special callback
New start chest message function allows to show chest messages:
```angelscript
void StartChestMessage(string &in asTextCategory, string &in asTextEntry, bool abShowYesNo, string &in asCallback);
```
#### Special callback: ```abShowYesNo```
If ```true```, displays _Yes & No_ options, otherwise only the _Continue_ option. Through ```asCallback```, which represents the _callback function name_, modders can catch what option the player chose.  
If ```abShowYesNo``` is set to ```true```:
```angelscript
void YourCallbackName(bool abYes)
{
    if (abYes)
    {
      /*
       Code for player pressing 'yes' / accepting
       */
    }
    else
    {
      /*
       Code for player pressing 'no' / declining
       */
    }
}
```
When ```abShowYesNo``` was set to ```false```, the player only saw the _Continue_ option and ```abYes``` is irrelevant and always equals to ```false```.
```angelscript
void YourCallbackName(bool abYes)
{
  /*
   Code for player pressing 'continue'
   */
}
```

With new [coin management script functions](#script-coin-management), a functional example can be using coins inside the ```StartChestMessage``` function directly:

```angelscript
void CallbackMerchant(bool abYes)
{
    if (!abYes) return; // Does not want to proceed (pressed decline as abYes == false)

    const int lItemPrice = 100;
    const int lPlayerCoins = GetCoins(); // new function; returns current player coins
    const bool bCanAfford = (lPlayerCoins >= lItemPrice);

    /* Can afford
     */
    if(bCanAfford)
    {
        AddCoins(-lItemPrice);
        //SetCoins(lPlayerCoins - lItemPrice); // alternative

        // Give bought item for example
        GiveItem(...)

        // Or heal
        AddPlayerHealth(...)

        // Or give a power up
        SetPlayerJumpForceMul(...)

        // Or unlock an action
        SetPlayerLeanDisabled(false);
    }  
    /* Can't afford
     */  
    else
    {
        // Not enough cash!
        SetMessage(...)
    }
}
```

***************************************************
# Journal Changes
**Keyword(s):** Game, UI, Accessibility, Modding

## Impact
* Added many new variables for mdders to customize the journal appearance with.
* Added difficulty gated mementos.

## Info
### New variables
Replaced most hard-coded values for variables loaded from the <u>menu.cfg</u> file.  

* Journal lists boundaries, positioning, icons, scale, etc.:
```xml
<Journal
  ...
  GuiLabelFontHeight  = "86"
  GuiMaxListY         = "1620"
  GuiHeaderSize       = "1080 115"
  GuiListHeaderY      = "234"
  GuiListStart        = "360"
  GuiListIconPad      = "-90 7"
  GuiListIconSize     = "72 72"
  GuiListEntrySpacing = "108"
  ...
/>
```

* Main journal menu and 'BACK' text variables:
```xml
<Journal
  ...
  MainGuiStartPosY          = "720"
  MainGuiLabelSize          = "720 90"
  MainGuiStartLabelSpacing  = "180"
  MainGuiLabelFontHeight    = "108"
  BackTextY                 = "1908"
  ...
/>
```

* Label appearance customization (including the animated pulsating effect):
```xml
<Journal
  ...
  MainGuiDefaultLabelColor        = "0.8 0.8 0.8 1"
  MainGuiSelectedLabelColor       = "1 1 1 1"
  MainGuiAnimateSelectedLabel     = "true"
  MainGuiSelectedLabelEffectColor = "1 0 0"
  ...
/>
```

* Navigation icons (arrows):
```xml
<Journal
  ...
  NavigationIconsSize						= "250 250"
  NavigationIconsOffsetX					= "288"
  ...
```

* Mementos UI:
```xml
<Journal
  ...
  QuestFontHeight     = "68"
  QuestTextMaxWidth   = "1800"
  QuestDashPadX       = "54"
  ...
```

### Difficulty gated mementos
Modders can use the ```ShowQuestLogMaxDifficulty``` integer variable under ```Journal``` category inside the <u>menu.cfg</u> file to control the maximum difficulty that has _mementos_ available not only as a rendered journal widget, but as a gameplay mechanic as a whole.  

```1``` is easy, ```2``` is normal, ```3``` is hard.

***************************************************
# Inventory Changes
**Keyword(s):** Game, UI, Accessibility, Modding

## Impact
* Changed controls to be more intuitive.
* Fixed widget focus bug: focus will no longer stick to the wrong widget in the inventory screen.
* Modders can choose to show the _coins_ (thalers) inventory widget for their full conversions.
* Added a refill animation for the oil widget.
* Added automatic grid centering logic.
* Modders can choose to disable frame graphics per inventory widget.
* Customizable font for item counters.
* Conditional player status visibility based on the current difficulty level.
* Revived hover effect for inventory slots.
* Added customizable max amounts per item type gated by difficulty level.

## Info
### Changed inventory contols
The goal here was to hit a middle ground where mouse usage still feels natural and gamepad is no longer awkward. 

| Action | Previously | Currently |
|---|---|---|
|Pick up an item | Press and hold down to keep selected | Press once to select |
| Use item | Double click the item | Pick up the item and press the _use_ prompt |
| Combine items | Press to select, hold down to keep selected, then release to drop a selected item onto another | Pick up by pressing once, then press the _combine_ prompt when above another item |

To perform item actions inside the inventory, the player must now pick up an item. Using the new [icon rendering](#revamped-input-icon-rendering) button prompts appear near the selected item:

| Prompt | Condition | Buttons |
|---|--|--|
|Use| Selected item is above the same or empty slot | ```LMB``` or ```A``` |
|Combine| Selected item is above another item | ```LMB``` or ```A``` |
|Cancel| Always when an item is selected | ```RMB``` or ```B``` |

While mouse controls were technically fine before, gamepad controls were never really adjusted. Now, gamepad users no longer need to use the drag-and-drop system designed for mouse input, mouse controls stays usable, and both mouse and gamepad controls are kept consistent with each other.

### Inventory widget focus bug
A _mouse enter_ callback was accidentaly registered for a _mouse leave_ event on inventory widgets. When a mouse _left_ a widget another _mouse enter_ was incorrectly called for that widget. - Fixed.

### Optional coins widget
Modders can toggle ```CoinsDraw``` under ```Inventory``` to ```true``` inside their full conversion's <u>menu.cfg</u> file:

```xml
<Inventory
  ...
  CoinsDraw = "true"
  ...
/>
```

This feature also includes functional language entries , seven additional <u>menu.cfg</u> configuration variables for widget positioning, a rendered coin counter display, and gamepad navigation.

**Language entries:**
```xml
<Category Name="Inventory">
  ...
  <Entry Name="Thalers">Thalers</Entry>
  <Entry Name="ThalersDesc">Thalers Description.</Entry>
  ...
</Category>
```

**New variables:**
```xml
<Inventory
  ...
  CoinsCenter         = "1245 490 1"
  CoinsLabelStartPos  = "1350 490 2"
  CoinsDrawFrame      = "false"
  CoinsFrameSize      = "280 -1"
  CoinsFrameHPadding  = "90 0"
  CoinsFrameVPadding  = "0 0"
  CoinsFrameOffset    = "86 0 0"
  ...
/>
```

### Oil widget refill animation
Instead of snapping instantly, the oil surface position is now interpolated.  

Control the speed using:
```xml
<Inventory
  ...
  OilLiquidUpdateSpeedMul = "10"
  ...
/>
```

Minor, but related to the oil widget, there are also new variables to tune the bubbles:
```xml
<Inventory
  ...
  OilBubblesSpeed   = "40"
  OilBubblesRandPos = "36"
  ...
/>
```

### Automatic grid centering
Setting the ```X``` and ```Y``` ```SlotsStart``` components to ```-1.0``` automatically centers the slots grid to be in the center of the screen.
```xml
<Inventory
  ...
  SlotsStart = "-1 -1 2"
  ...
/>
```

### Optional frame graphics
For full conversions, modders can choose to not render, or keeping rendering, frame graphics over individual inventory widgets using new <u>menu.cfg</u> variables:
```xml
<Inventory
  ...
  SlotsDrawFrame        = "true"
  CoinsDrawFrame        = "true"
  HealthDrawFrame       = "true"
  SanityDrawFrame       = "true"
  TinderboxesDrawFrame  = "true"
  OilDrawFrame          = "true"
  JournalDrawFrame      = "true"
  ItemTextDrawFrame     = "true"
  ...
/>
```

### Counter font
The counter displayed next to stackable items now loads a separate font, now customizable under:
```xml
<Inventory
  ...
  CounterFont = "inventory_counter.fnt"
  ...
/>
```

### Difficulty gated player status
The new ```ShowPlayerStatusMaxDifficulty``` integer variable allows to switch to an alternative, reduced layout, when the current difficulty level exceeds that variable: ```1``` is easy, ```2``` is normal, ```3``` is hard.  

A reduced layout hides _player's status_, which includes the oil, health, and sanity widgets.  

This feature was originally supposed to be available exclusively for the hard difficulty level, therefore the following variables are somewhat misleading, but they work for all difficulty levels:
```xml
<Inventory
  ...
  JournalCenterHardDifficulty 			= "1008 1080 1"
  JournalLabelCenterHardDifficulty		= "1008 1249 2"
  TinderboxesCenterHardDifficulty     	= "2815 1080 1"
  TinderboxesLabelCenterHardDifficulty	= "2825 1249 2"
  ...
/>
```

### Slot graphic
It is now possible to use slot images for grid cells. Additionally, the hover effect for grid cells now works too and is configurable through the following variables:
```xml
<Inventory
  ...
  SlotDrawImage                 = "true"
  ...
  SlotDrawMouseOverImage        = "true"
  SlotMouseOverImageFadeInMul   = "5.0"
  SlotMouseOverImageFadeOutMul  = "1.5"
  ...
/>
```

### Maximum item type amounts
New variables under the ```Inventory``` category of the <u>game.cfg</u> file define the maximum amounts of a certain item types the player can pick up:
```xml
<Inventory
  ItemMaxCount_MinDifficulty  = "3"

  Health_MaxAmount            = "3"
  Sanity_MaxAmount            = "3"
  LampOil_MaxAmount           = "3"
  Tinderbox_MaxAmount         = "10"
/>
```

```ItemMaxCount_MinDifficulty``` is the minimum [difficulty level](#difficulty-levels) required for the subsequent variables to take effect.  
```1``` is easy, ```2``` is normal, ```3``` is hard.

***************************************************
# Expanded Message Handler
**Keyword(s):** Game, UI, Modding

## Impact
* Substantial changes to [_chest messages_](#removed-magic-numbers).
* Exposed variables for the _quest added_ message.
  * Added an conditional button prompt to open the quest log.
* Exposed variables for the general _on screen messages_.
* Added support for HPL3-style pick up animation with a fallback to legacy.
* Added support for in-game achievement messages.

## Info
### 'Quest added' message
Added variables for modders to tune the _quest added_ messages with. It is now possible to control the distance from the screen's edge, duration of the message, and whether the icon pulsates (glows).
```xml
<Messages
  ...
  QuestAddedIconPadding       = "72 72"
  QuestAddedMessageDuration   = "3"
  QuestAddedMessageOscillate  = "false"
  ...
/>
```
Note that _quest added_ messages will not show should the _quest log_ be [gated by the difficulty level](#difficulty-gated-mementos).

#### Conditional button prompt
On the easy difficulty level, a [button prompt](#icons-rendering) to open the _quest log_ journal screen is rendered below the _quest added_ icon.

### General game messages
It is now possible to change the font, max message width, line spacing, starting vertical position, and text color using the following variables inside <u>menu.cfg</u> under the ```Messages``` category:
```xml
<Messages
  DefaultFont           = "game_messages.fnt"

  GameMessageFontSize   = "72 72"
  GameMessageMaxWidth   = "2520"
  GameMessagePadY       = "2"
  GameMessageTextStartY = "1200"
  GameMessageTextColor  = "1 1 1 1"
  ...
/>
```

### 'Item picked up' messages
The message handler now supports two types of item pick up messages and displays whichever is [enabled by the player](#item-picked-up-message-style).

#### Legacy pick up message
Writes out the original '_Picked up [item name]._' message.

#### HPL3-style pick up message
Uses the picked-up item's original icon graphic (does not need additional resources) to animate it docking and oscillating next to the _quest log_ message.  

Up to three items can be rendered docked next to each other with automatic positioning. If the picked item count should exceed three, the items get queued with their animation postponed until a spot frees up and the existing messages move out of the way.  

Modders can be use the following variables to tune the duration, padding, and oscillation of the message:
```xml
<Messages
  ...
  ItemPickupMessageDuration     = "4"
  ItemPickupMessageIconPadding  = "72 72"
  ItemPickupMessageOscillate    = "false"
  ...
/>
```

### Achievement messages
The message handler now has the ability to show achievement message in the form of oscillating achievement graphic icons passed in by the [local achievement handler](#local-achievement-handler). Achievement messages can get queued, and their message postponed, should an achievement message be requested by the achievement handler while _both_ spots for the messages are occupied.  

Modders can be use the following variables to tune the duration, padding, and oscillation of the message:
```xml
<Messages
  ...
  AchievementMessageDuration    = "5"
  AchievementMessageIconPadding = "72 72"
  AchievementMessageOscillate   = "false"
  ...
/>
```

***************************************************
# Loading Screen
**Keyword(s):** Game, UI, Modding

## Impact
* Exposed new variable for load screen customization for modders.
* Modders can one-off load screen that do not interfere with properly enumerated load screen sets.
* Custom [hard difficulty](#difficulty-levels) general loading screen image.

## Info

### Customization
Modders can now customize the 'Loading' text font, as well as its normal and its special color. It is now also possible to change the color of the normal loading screen text.

```xml
<LoadScreen
  ...
  LoadingFont             = "loadscreen_loading.fnt"

  FontColor             = "1.0 1.0 0.88 1.0"
  FontLoadColor         = "1 1 1 1"
  FontLoadColorSpecial  = "1 0 0 1"

  TextPadY              = "2"
  ...
/>
```

### One-shot load screens
Modders can force a singular special load screen to show on the next map load without breaking the progress and setup of normal load screen created using the original ```SetupLoadScreen()```.  

One shown the game goes back to showing the previous load screen set.  

Relevant function: 
```angelscript
void SetupOneShotLoadScreen(string &in asTextCat, string &in asTextEntry, string &in asImageFile);
```

### Hard general load screen image
When on the _hard difficulty level_, the general loading screen shown around the main menu uses a separate image file:

| Difficulty | Easy/Normal | Hard |
|--|--|--|
|Image| <u>menu_loading_screen.jpg</u> | <u>menu_loading_screen_hard.jpg</u>|
***************************************************
# Hints
**Keyword(s):** Game, UI, Modding

## Impact
* Exposed a couple of <u>menu.cfg</u> variables in place of old hard-coded magic numbers.
* Hints move _up_ when in the inventory.

## Info
New variables:
```xml
<Hints
  TextMaxWidth    = "2448"
  TextYieldSpeed  = "5"
/>
```

```TextMaxWidth``` controls the maximum width of a hint before wrapping, while ```TextYieldSpeed``` controls the speed of the hint height increasing when the inventory is opened.

***************************************************
# Subtitles
**Keyword(s):** Game, UI, Modding

## Impact
* Created a new ```Subtitles``` category <u>menu.cfg</u> that controls subtitles.
  * Used for the ```SoundStream``` insanity events.
  * Used for _Play Voice_ effect.

## Info
### Subtitle text
The _Play Voice_ effect and ```SoundStream``` insanity event now read from the ```Subtitles``` category inside <u>menu.cfg</u>. Subtitle positioning, line spacing, font color and size, and line width are now customizable:
```xml
<Subtitles
  DefaultFont     = "subtitles_text.fnt"
  DefaultFontSize = "65 65"

  TextRowWidth    = "2160"
  ...
  TextY           = "2088"
  TextPadY        = "2"
  TextColor	      = "1.0 1.0 0.88 1.0"
/>
```

### Animated subtitles
A new variable in the <u>menu.cfg</u> file under ```Subtitles``` named ```TextDisplaySpeed``` controls the animation speed:
```xml
<Subtitles
  ...
  TextDisplaySpeed  = "0.05"
  ...
/>
```

The value defines amount of seconds that pass until a new character is revealed. The animation is not directly synchronized with the spoken audio and new (or old) subtitle entries are automatically supported.  

The player must have the feature [enabled](#animated-subtitles).

***************************************************
# Focus Text
**Keyword(s):** Game, UI, Modding

## Impact
* Exposed variable for modders to tune.

## Info
Removed most hard-coded magic numbers and replaced them with variables that are now inside <u>menu.cfg</u> under ```FocusText```:

```xml
<FocusText
	DefaultFont       = "focustext_font.fnt"
	DefaultFontSize   = "79 79"

	FocusTextY        = "1350"
	FocusTextMaxWidth = "1800"
	FocusTextPadY     = "2"
	FocusTextColor    = "1 1 1 1"
/>
```

***************************************************
# Player Death
**Keyword(s):** Game, UI, Gameplay

## Impact
* Modders can customize the death screen text.
* Added new _hard difficulty_ death logic.
* Game now differentiates between types of deaths.

## Info
### Customizable death screen text
Modders can change the font, its size, its initial size, horizontal and vertical aligment, and maximum line width using the following new attributes located inside the <u>menu.cfg</u> file.
```xml
<DeathScreen
	DefaultFont 							= "deathscreen_text.fnt"
	DefaultFontSize 						= "173 173"

	TextX 									= "1920"
	TextY 									= "1080"
	TextZoomStartMul						= "2"
	TextWrapMaxX 							= "1980" 
/>
```

### Hard difficulty death
Hard difficulty death is handled separately. Unlike normal deaths, no checkpoint or automatic save loading happens after the sequence ends, or a death hint is shown, and the player is returned to the main menu. If perma death is enabled too, the game quits instead.  

The game can now recognize an _out of bounds_ death via the new ```eLuxPlayerDeathType``` enum. In this case, the hard difficulty death is not permanent.

To customize the _hard difficulty_ death sequence, modders can use the following variables located inside the <u>game.cfg</u> file under ```Player_General```. The two variables control the sound to be played on a hard difficulty death and the time it takes for the death event to end:

```xml
<Player_General
  ...
  Death_HardSound							= "player_react_guardian"
  Death_HardTime							= "7.0"
  ...
/>
```

***************************************************
# Player Movement
**Keyword(s):** Game, Gameplay

## Impact
* Disabled air strafing.
* Added running toggle mechanic.
* It is no longer possible to spam jump.
* Visually improved climbing a ladder.
* Fixed ladder fall damage immunity.
* Fixed a crouch jump bug.

## Info
### Removed unrealistic air strafing
Previously, it was possible to jump then steer the play character while in air; it was also possible to jump while stationary and accelerate in a certain direction after already airborne. Jumping correctly now requires building up sufficient speed and committing to a specific direction before jumping.  

### Run toggling
Running now supports a toggle mode. When [enabled](#toggle-run), the _run_ button is not required to be held; instead, pressing it once initiates running. To stop running, the player must press the _run_ button again when already running.  

Note that several actions and events can automatically toggle running, such as coming to a full stop or crouching.

### Fixed jump-spamming
A new [```JumpCooldown``` variable](#player-movement) defines the mandatory cooldown between individual jumps. If the player prompts the _jump_ action when the cooldown is yet to end, the jump gets buffered and the player character jumps once the cooldown cools down.

### New ladder climbing logic & camera movement
#### Jumping on a ladder
Jumping now pushes the player off _away_ from the ladder. Originally, jumping allowed to gain vertical height possible to skip ladders with.  Jump-off strength is controlled by a new [```JumpOffStartForce```](#player-movement)variable.  

Jumping vertically is still possible once near the top of the ladder.

#### Crouching on a ladder
When climbing a ladder, the _crouch_ action leaves the state and pushes the player character downwards.

#### Climbing a ladder
Attaching to a ladder is now much smoother.  

Climbing the ladder now happens sooner as the player character's feet are no longer required to surpass the height of the top of the ladder. When about half the player character's body height is higher than the top of the ladder, the _ladder player state_ initiates the climbing logic:
* looks for a spot pass the ladder;
* when found, smoothly moves the player toward it

During the climbing state, collision is temporarily disabled. The logic as a whole should also fix a ladder climbing bug in which the player is forced to walk forwards _on air_ when reaching the top despite no user input.


#### Modified ladder camera movement
Added periodic acceleration and deceleration, and a new '```ClimbRoll```' camera roll type, synchronized with the step sounds  to roughly simulate climbing individual steps.

### Fixed ladder fall damage immunity
Fixed a possible exploit that cancels all fall damage by interacing with a Ladder area. Interacing with a ladder when falling now uses the existing ```FallDamage``` variables inside the ```Player_General``` category of the <u>game.cfg</u> configuration file, to determine the severity of the fall. Low to medium severity fall damage amounts result in damage given to the player. High fall speeds give greater fall damage and prevent attachment to the ladder altogether.  

#### Knockback
The [```FallDamageLadderBounceBackAmount```](#player-movement) variable controls the horizontal 'knockback' _away_ from the ladder when attachment is attempted while falling too fast.

### Crouch-jump bug
It was possible to _jump_ even if the limited space above the player did not allow them to _uncrouch_. - Fixed.

***************************************************
# Player View
**Keyword(s):** Misc, Game

## Impact
* The player camera now subtly sways when idle.
* Player character movement can now affect camera field of view and aspect.
* Player's hands now dynamically react to changes in player and camera state.
* Added camera roll to bobbing.

## Info
### Movement camera modifiers
* Running increases field of view and aspect.
* Crouching lowers field of view.
* Bobbing now also applies subtle roll, _'bob roll'_.
  * Syncronized with bobbing. 
  * The bob roll strength increases as player health decreases.
  * _Inspired_ by [Amnesia: Remodded](https://github.com/NB-NutBoi/Amnesia-Remodded).  

### Player hands modifiers
#### Hand offset modifiers
| Modifier | Original | New |
|--|--|--|
|Head bob | Offsets hands position |Offsets hands position scaled with sanity amount |
|Crouching | N/A | Hands raise up |
|Lean | N/A | Hands offset towards the oposite side |
|Camera sway | N/A | Hands offset based on idle camera sway |
| Camera pitch | N/A | Hands lag behind camera pitch |
| Camera fov | N/A | [FOV-corrected](#field-of-view-details)|
| Health & sanity | N/A | Offset hands vertically |
| Sanity tremble | N/A | Hands tremble when low on sanity |

#### Camera hands modifiers
| Modifier | Original | New |
|--|--|--|
|Pitch | Averaged history smoothing | Exponential lag|
|Yaw | Averaged history smoothing | Predictive lead |
|Roll | Averaged history smoothing | Predictive lead + bob roll|

The new code is also framerate independent.

Controlling the new _lead prediction_ logic inside the <u>game.cfg</u> configuration file:
```xml
<Player_General
  ...
  HandsPosLagSpeed          = "20"
  HandsPosLeadPredictionMul = "0.3"
  HandsPosLeadSpeed         = "4"
  ...
/>
```

Controlling the new hands Z axis rotation inside the <u>game.cfg</u> configuration file:
```xml
<Player_Movement_Normal
  ...
  CrouchHandsBobRotZ  = "1.5"
  WalkHandsBobRotZ    = "5.0"
  RunHandsBobRotZ     = "2.5"
  ...
/>
```

#### Flicking
On the _hard_ difficulty level, rotating the camera too fast [causes the lantern to dim](#hard-light-source).

Controlling the new hard difficulty _flick_ logic inside the <u>game.cfg</u> configuration file:
```xml
<DifficultyLevel_Hard
	...
	Player_Lantern_FlickSound 				= "ui_lantern_liquid"
	Player_Lantern_FlickDimMinDegPerSec 	= "5.0"
	Player_Lantern_FlickSoundMinDegPerSec 	= "15.0"
	...
/>
```

***************************************************
# Updated Flash Effect
**Keyword(s):** Game, Rendering, UI

## Impact
* Can now also render a vignette effect (not just a fullscreen rectangle).
* Customizable color of the effect.
* Fixed a bug that left the effect permanently rendered in inventory and journal.

## Info
References a <u>hud_vignette.jpg</u> file for the vignette effect used when ```DrawVignette(true)``` is called.

***************************************************
# Updated Hurt Effect
**Keyword(s):** Game, Rendering, UI

## Impact
* The effect rendered when hurt now uses a separate shader.
* Adds a pulsating vignette effect.

## Info
The original GUI texture overlay hurt effect was exchanged for a proper fullscreen fragment shader and no longer loads the eight <u>hud_hurt_noise00.dds</u> - <u>hud_hurt_noise07.dds</u> textures.  

The game expects a <u>posteffect_hurt_frag.glsl</u> shader file with the following uniforms:
```glsl
uniform float afIntensity;
uniform vec3 avLumWeights;

uniform float afT;

uniform float afNoiseStrength;
uniform float afNoiseSize;
uniform float afNoiseUpdateFreq;
```

A new texutre, <u>hud_corner_demi_vignette.jpg</u> is loaded for a pulsatting vignette effect tuned by new <u>menu.cfg</u> variables:  
```xml
<PlayerHudEffect
  ...
  HurtVignetteFinalColor  = "0.5 0.07 0.01 1"
  HurtVignetteStartHealth = "55"
/>
```

```Hurt_NoiseAlpha```, ```Hurt_NoiseFreq```, and ```Hurt_NoiseColor``` are no longer read from the <u>game.cfg</u> configuration file.

***************************************************
# Improved Damage Splats
**Keyword(s):** Game, Rendering, UI

## Impact
* Modders can customize damage splash sizes.
  * Dynamically scaled smear speed based on configured scale
* Smoother smearing.
* Restored ```AcidSplat``` damage splat.

## Info
Variables are located inside the <u>menu.cfg</u> file.
### Customizable splat sizes
When set to ```-1.0```, the original image size is used.
```xml
<PlayerHudEffect
  DamageSplashSize_BloodSplat = "5000 5000"
  DamageSplashSize_Claws      = "5000 5000" 
  DamageSplashSize_Slash      = "5000 5000"
  DamageSplashSize_AcidSplat  = "5000 5000"
  ...
/>
```

### Customizable smear speed
```xml
<PlayerHudEffect
  ...
  DamageSplashSmearSpeedMul_BloodSplat  = "3"
  DamageSplashSmearSpeedMul_Claws       = "0.75"
  DamageSplashSmearSpeedMul_Slash       = "0.05"
  DamageSplashSmearSpeedMul_AcidSplat   = "3.1"
  ...
/>
```

### Customizable fade speed
```xml
<PlayerHudEffect
  ...
  DamageSplashFadeMul_BloodSplat  = "1.0"
  DamageSplashFadeMul_Claws	      = "0.85"
  DamageSplashFadeMul_Slash	      = "0.75"
  DamageSplashFadeMul_AcidSplat   = "1.05"
  ...
/>
```

#### Hard difficulty fade speed
For the [hard difficulty level](#difficulty-levels), an additional ```DamageSplashFadeMul_HardDifficulty``` multiplier variable is read. It multiplies the amount of time it takes for a damage splat to fade out.

### Smoother smear
Added a third overlapping image layer.

### Acid splat
HUD graphics for the acid splat already existed in the game's directy. Now it's usable and customizable. The ```GivePlayerDamage(..)``` function accepts ```"acid"``` for the ```type``` arguement.

***************************************************
# Local Achievement Handler
**Keyword(s):** Game, UI, Modding

## Impact
* Game now supports achievements managed and handled independently by the game itself.
* Modders can create achievements specific to their custom stories and full conversions.
* Players can unlock achievements specific to the custom stories and full conversions they are playing.
* Player can browse locked and unlocked achievements in the new achievements window.

## Info

Main game achievements (or full conversion achievements) are registered and shared across all profiles. The actual progress in unlocking registered achievements is per-profile. For custom stories—they maintain separate achievement files in their respective directories.

### Achievement files
Two automatically generated files specific to achievements exist: 
* <u>def.achiv</u>, a _definitions_ files. Holds achievement definitions including its name and a randomly generated five-digit key. This file is loaded to populate the new achievement window with achievements.
* <u>prog.achiv</u>, a _player progress file_. Stores the number of completed achievements and a list of achievement keys mapped to exact achievements that were unlocked. This file is loaded to mark achievements as unlocked inside the new achievement window.

### Achievement window
When at least one achievement is registered, a new main menu entry, 'Achievements', automatically appears. Clicking it opens the new achievement window listing all achievement, showing their icon (or a general locked icon if not unlocked), name, and descriptions. For recently unlocked achievements the ```*``` symbol appears next to their names.

### Creating & using achievements
1. Think of an achievement for the player to unlock, for example:
   * **Logic**: Must find 5 tinderboxes.
   * **Name**: ```Scavenger```.
2. Create the achievement for the new _achievement window_.
   * Use the ```CreateAchievement("scavenger");``` function.
   * Because, in this example we chose ```scavenger``` as the name, both the image and the language entries will use this name:
     * For language entries combine the lower-case version of the achievement name with ```_Name``` appended for the _name language entry_, and ```_Desc``` appended for the _description language entry:
     ```xml
     <CATEGORY Name="Achievements">
      <Entry Name="scavenger_Name">Scavenger</Entry>
      <Entry Name="scavenger_Desc">Find 5 tinderboxes.</Entry>
     </CATEGORY>
     ```
     * For a custom achievement image use a .JPG image file (same name as the achievement) located in <u>achievements/**scavenger.jpg**</u>.
       *  For modders creating full conversions—locked achievements _always_ load the <u>achievements/**locked.jpg**</u> file.
   * Reward the player when they pick up the fifth tinderbox:
    ```angelscript
    void EntityCallback(string &in asEntity, string &in asType)
    {
        // Return if not a "OnPickup" callback
        if(asType != "OnPickup") return;

        // Return if the picked up entity was not a tinderbox
        if(StringContains(asEntity, "tinderbox") == false) return;

        // Count how many tinderboxes were picked up
        AddGlobalVarInt("PickedUpTinderboxes", 1);

        // Return if the amount of picked up tinderboxes is less than 5
        if(GetGlobalVarInt("PickedUpTinderboxes") < 5) return;
        
        // Unlock the achievement if the amount of picked up tinderboxes exceeded 4.
        // Achievements can only be unlocked once! No need to check if already unlocked.
        UnlockAchievement("scavenger");
    }
    ``` 

#### Achievement ideas
* Since an achievement can be created whenever, if it is desired for the achievement to be _hidden_ (e.g., when it contains spoilers), use the ```CreateAchievement(..)``` function when it will be expected for the player to hold sufficient knowledge.
* _New Game Plus_-style logic is technically possible:
  * Use the ```CreateAchievement(..)``` function at the very end of the game, creating achievements for the player to unlock on their next run.
  * Gate achievement creation based on already unlocked achievements:
    * Conditions such as the following require the player to first reach two endings before another achievement gets added to the list of achievement in the achievement window:
    ```angelscript
    if(GetAchievementUnlocked("ReachEnding1") && GetAchievementUnlocked("ReachEnding2"))
    {
        CreateAchievement("NotOverYet");
    }
    ```

### Debugging achievements
When developer mode, debug menu, script debug, or quick-saving is enabled, achievements are allowed to show their [achievement unlock message](#achievement-messages) repeatedly for debugging purposes (testing a certain achievement unlock logic without having to reset the [achievement files](#achievement-files)).  

This works because when _debugging_, the achievement handler skips writing to its files, therefore achievements aren't actually unlocked in this state.

***************************************************
# Expanded Emotion Stones
**Keyword(s):** Game, Gameplay, Modding

## Impact
* Players now see a leave button prompt.
* Players have it harder to accidentally re-enter the stone clicking rapidly to leave it.
* Act as save points on hard difficulty.
* Modders can appreciate [expanded emotion flash customizability](#emotion-flash-effect).

## Info
* The leave prompt is rendered through the [new inline button icon rendering](#icons-rendering). The relevant language entry is located under the _General_ category:
  ```xml
  <CATEGORY Name="General">
    ...
    <Entry Name="EmotionExit">$ButInteract Leave</Entry>
    ...
  </CATEGORY>
  ```

* A cooldown after exiting was added. The emotion stone is not clickable for a small moment after the _emotion flash_ effect full fades out.

### Emotion stones as save points
When on the _hard difficulty_, emotion stones act as save points. A new boolean _type_ variable '```HardSetCheckPoint```' determines whether clicking the emotion stone creates a '_resume_' or '_checkpoint_' [hard difficulty save](#hard-saving).  

Once interacted with, that particular emotion stone on hard difficulty can no longer be used again to save the game. Saving additionally fades out the prop's effects (like illumination) and lights.  

Moreover, when saved, the _emotion flash_ supports writing a message notifying the player that their game was saved using new language entries:
```xml
<CATEGORY Name="MainMenu">
  ...
  <Entry Name="Saved">Progress saved.</Entry>
  <Entry Name="SavedCheckPoint">Progress saved. Checkpoint set.</Entry>
  ...
</CATEGORY>
```

***************************************************
# Touched-up Credits
**Keyword(s):** Misc, Game, Modding

## Impact
* Exposed variables for customization.
* Modders can show own codes after credits.

## Info
### New variables
The original credits code contained a good amount of hard-coded "magic" numbers. They are now located for customization inside <u>menu.cfg</u> under _credits_:
```xml
<Credits
  ...
  SecretTextFontSize                    = "63 63"

  NormalFontColor 						= "1 1 1 1"
  HeaderFontColor 						= "0.8 0.8 0.8 1"
  TheEndFontColor 						= "1 1 1 1"
  SecretTextFontColor 					= "0.65 0.65 0.65 1"

  NormalFontPosX      					= "1920"
  HeaderFontPosX      					= "1920"
  TheEndTextPos       					= "1920 1044"
  SecretCodeTextPos   					= "1920 2016"

  YPos                					= "2160"
  MaxTextWidth        					= "3600"
  MusicFadeY          					= "432"
  FadeOutY            					= "1008"
  TextAlphaFadeY      					= "1080"

  MusicFadeVolumeSpeed					= "0.1"
  MusicVolume                           = "1"
  MinSkipTime                           = "3"
  ...
/>		
```

### Custom codes
Calling the ```AddKeyPart(int alKeyPart)``` script function right before ```StartCredits(...)``` allows modders to set up own encoded codes shown after the credits end. To create own key, input an integer number that converts to a specific string using Base36 encoding.

Examples:  
```1811888685```  →   ```tyr299```  
```1474100248```  →   ```odn314```  
```1304038045```  →   ```lke271```  

***************************************************
# Optional Item Deletion After Pickup
**Keyword(s):** Misc, Game, Modding, Scripting

## Impact
* Modders can now choose to **not** destroy an item entity after it is picked up.

## Info
New instance variable ```KeepAfterPickup``` for items defines whether the item entity gets permanently deleted after picked up by the player. Toggling this option to ```true``` does not destroy the item, just sets it inactive. This keeps it available for the modder to use. Example:
* Imagine a button that sets an item entity named ```oil_01``` active everytime it's pressed.
    * With ```KeepAfterPickup``` set to ```true``` the button sets the same ```oil_01``` entity active over and over enabling the player to pick up—what appears to them—as different oil items.
    * With ```KeepAfterPickup``` set to ```false``` (default behavior), after already picked up once, pressing the button again throws a warning that the entity ```oil_01``` does not exist.

***************************************************
# Enemy Step Sounds
**Keyword(s):** Misc, Game, Sound
 
## Impact
* Allows modders to setup enemies that make step sounds depending on the surface they are walking on (similar to the player).

## Info
A new _type variable_ for the base ```Enemy``` class called ```MakesStepsSounds``` enables this feature. When enabled, on every _step event_ inside the enemy's animation, the game runs a check to see what material the enemy stands on and attempts to play an appropriate sound.  

The syntax for these sounds is: <u>enemy_step_[material name].snt</u>.  
Examples: <u>enemy_step_dirt.snt</u>, <u>enemy_step_metal.snt</u>, <u>enemy_step_rock.snt</u>.

***************************************************
# Flashback Skip
**Keyword(s):** Game, Accessibility

## Impact
* Players can skip flashbacks.

## Info
When a flashback is currently active an additional label '_Skip Flashback_' appears in the pause menu. When clicked, the flashback is stopped prematurely with its callback called.

***************************************************
# Variable Sanity & Health Gain Flash Effect
**Keyword(s):** Game, Gameplay

## Impact
* The _sanity gain flash effect_ is more pronounced if on lower sanity.
* The _healing flash effect_ lenght is affected by the item's healing strength
  * The effect is longer on the hard difficulty level to imply [gradual healing](#hard-healing).

***************************************************
# Emotion Flash Effect
**Keyword(s):** Game, UI, Modding

## Impact
* Expanded customizability for modders.

## Info
### Emotion flash effect customizability
Removed hard-coded numbers in place for 11 new variables inside the <u>menu.cfg</u> configuration file under the ```EmotionFlash``` category.  

```xml
<EmotionFlash
	BackgroundColor							= "0.05 0.05 0.05 1"

	DefaultFont 							= "loadscreen_text.fnt"
	DefaultFontSize 						= "72 72"
	SavedGameFont							= "subtitles_text.fnt"
	SavedGameFontSize						= "65 65"

	TextStartY								= "1080"
	TextSavedStartY							= "360"
	TextPadY								= "2"
	TextColorDefault						= "1.0 1.0 1.0 1"
	TextColorSaved							= "0.5 0.5 0.5 1"
	TextMaxWidth							= "1800"
/>
```

* ```BackgroundColor```: color of the flash effect.
* ```DefaultFont```: font for the main text.
* ```DefaultFontSize```: font size for the main text.
* ```SavedGameFont```: font for the ['saved game'](#emotion-stones-as-save-points) text.
* ```SavedGameFontSize```: font size for the ['saved game'](#emotion-stones-as-save-points) text.
* ```TextStartY```: main text vertical position.
* ```TextSavedStartY```: ['saved game'](#emotion-stones-as-save-points) text vertical position.
* ```TextPadY```: vertical spacing between lines of text.
* ```TextColorDefault```: main text font color.
* ```TextColorSaved```: ['saved game'](#emotion-stones-as-save-points) text font color.
* ```TextMaxWidth```: maximum line width before wrapping.

***************************************************
# Fear of Dark
**Keyword(s):** Misc, Game, Gameplay

## Impact
* Players can lower the global amount of sanity lost by all events by staying near lights.

## Info
Fear of Dark is, despite its name, a reward system. The player can be anywhere from 0% to 100% fearful of the dark. Fear of dark decreases when in a bright environment or near a bright light source **(lantern light is excluded!)** and increases when in the dark.  

Staying near a static, external light source long enough builds up temporary immunity to increasing one's fear of dark once the well-lit spot is left.

Being at 100% does nothing gamplay-wise; however, having 0% fear of dark dampens all calls to decrease the player sanity by a [pre-defined multiplier](#player-fears).

The intention behind the fear of dark mechanic is to give static light-sources—such as candles—and tinderboxes more gameplay value. While the lantern provides portable light source, static lights will lower the player's fear of dark and give temporary sanity protection.

***************************************************
# Automatic Sanity Boosts
**Keyword(s):** Game, Gameplay

## Impact
* Players receives various (tiny) sanity boosts by performing certain actions inside the game.
  * Modders can customize the amount replenished.

## Info
| Type | Event |
|--|--|
|```Default```| ```GiveSanityBoost()``` |
|```DefaultSmall```| ```GiveSanityBoostSmall()``` |
|```ItemPickup```| Picks up an item |
|```ItemUse```| Uses an item successfully |
|```DiaryPickup```| Finds and picks up a diary entry |
|```NotePickup```| Finds and picks up a note |
|```EnemyEvasion```| Evades an enemy / enemy loses the player |
|```EnemyFlinch```| Flinches / hurts an enemy |
|```EnemyDistraction```| Distracts an enemy |
|```MemoryStone```| Finds and interacts with a memory stone |
|```TinderboxUse```| Uses a tinderbox to light a lamp |
|```Healed```| Replenishes health |
|```LanternRefill```| Refills their lantern |
|```Flashback```| Enters a flashback |
|```QuestComplete```| Completes a quest |
|```QuestAdd```| Writes down a memento |

***************************************************
# Polished Sanity Collapse
**Keyword(s):** Misc, Game, Gameplay

## Impact
* The sanity collapse event consists of additional event steps.
* Modders can customize the event speed.

## Info
Modders can control the event speed multiplier for the sanity collapse event using the new ```InsanityCollapse_EventSpeedMul``` float variable inside the <u>game.cfg</u> file under the ```Player_General``` category:

```xml
<Player_General
  ...
  InsanityCollapse_EventSpeedMul = "0.65"
  ...
/>
```

***************************************************
# Smoother Head Spin
**Keyword(s):** Misc, Game

## Impact
* Smoother head spin effect when the player receives damage.

***************************************************
# Critters
**Keyword(s):** Misc, Game, Physics, Modding

## Impact
* Critters can take damage from impacts and be killed.
* Modders can use a new ```StopSpeedFactor``` float _type variable_ to control how quickly critters come to a full stop after movement.

## Info
### Critter damage
Critters now register a _body collide callback_ that calls ```GiveDamage()``` which reduces health. ```OnHealthChange()``` detects zero health and calls ```OnKillCritter()```.

New _type variable_ ```DeathSanityAdd``` adds to player's sanity on critter death (or subtracts if the value is negative). ```DeathEntityScale``` controls the scale of the spawned 'death' entity. 

Miscellaneous stuff includes spawning the death entity through the game's ```cLuxMap``` instead of the engine's ```cWorld``` for proper setup and integration, and correctly using world coordinates to spawn the _death particle_.

### Stop speed factor
A new, ```StopSpeedFactor``` float _type variable_, controls how quickly critters come to a full stop after movement.

***************************************************
# Lamp Prop Light Impulse
**Keyword(s):** Misc, Game, Physics, Modding

## Impact
* Modders can specify impulse strength added to lamp entities when they become lit by the player.
  * Makes hanged lamps swing when lit, for example.

## Info
Use ```LitImpulse``` type var for _Lamp_ prop type. Specifies the impulse strength.

***************************************************
# Lamp Prop Self-Shadowing
**Keyword(s):** Misc, Game, Modding, Rendering

## Impact
* It's possible for shadow-casting lamp props to not cast own shadow.

## Info
Setting the new ```CastsShadowByOwnLight``` user defined variable to ```False``` and using spot lights, modders can create shadow-casting _lamp_ props that will **not** cast a shadow from their own geometry.

***************************************************
# Updated Particle Editor
**Keyword(s):** Editors, Accessibility, UI

## Impact
* Modders can toggle axes.
* Modders can toggle the grid.
* Modders can lock the camera to grid.
* Modders can reset the camera position to its default state.

## Info
The _View_ main menu options now contains _Draw Axes_ to toggle axes visibility, _Draw Grid_ to toggle grid visibility, and _Reset_ to reset the camera back to the center of the world.

A new _Controls_ main menu option holds the _Lock Camera to Grid_ toggle.  

The controls also received their own [shortcuts](#new-editor-shortcuts).

***************************************************
# Extended Lamp Prop Light Connections
**Keyword(s):** Misc, Game, Modding

## Impact
* Modders can connect several lights to a single lamp prop.
* Modders no longer need to set lights to a black color manually.

## Info

### Multiple lights
The ```ConnectedLight``` instance variable now accepts multiple lights; i.e., one _lamp_ can affect/control multiple external lights in the map.  
Separate light names by _space_ or _commas_: ```PointLight_1, PointLight_2, PointLight_3```.

### Averaged color
Connected lights do not use the _first light's_ color to calculate the final connection color anymore. All lights' colors of the _lamp_ are summed and averaged for the final connection color.

### Connected lights initialize to black
```ConnectionLightStartBlack```, a new boolean instance variable, allows modders to keep all connected lights bright to visualize their radii and positions when mapping. The game then discards the color, initializes connected lights to black, and only the _lamp_ prop lights' colors are taken into account calculating the connection color.

Set this value to ```false``` (default) if it's desired for the color of the _connected light_ and the _connecting lamp_ to be _mixed_.

***************************************************
# Impact Particles & Surface Normals
**Keyword(s):** Misc, Game

## Impact
* Impact particles are now rotated based on the physics impact's normal direction.

## Info
Works for particles with ```Use Direction``` enabled and ```World``` coordinate system chosen.

***************************************************
# Play Time Tracker
**Keyword(s):** Misc, Game

## Impact
* Game automatically tracks play time per save file.
* Players can check their play time in the _load game_ menu and _pause menu_.
* Modders can get the player's current play time.

## Info
A new class, ```cLuxPlayTimeTracker```, tracks the player's play time. Play time tracking is bound to save files and tracked during _game_, _journal_, and _inventory_ states.

***************************************************
# Main Menu Changes
**Keyword(s):** Misc, Game, UI, Modding

## Impact
* The main menu now renders most visually relevant post effect shaders.
* Modders can customize the main menu to a greater extent.
* The main menu logo can now be up to 1020x1020 resolution (originally 510x510).

## Info
### Main menu post effect shaders
Originally, the main menu map was not assigned any post effects to render. Now the list of rendered post effects consists of:
* [Bloom](#rewrote-the-bloom-post-effect-shader),
* [tonemapping & exposure](#tone-mapping--exposure),
* [color grading](#color-grade-post-effect-shader),
* [lens distortion](#lens-distortion-post-effect-shader),
* [FXAA](#fxaa-post-effect-shader),
* [sharpen](#sharpen-post-effect-shader).

### Main menu customization
**Relevant variables**
```xml
<Main
  ...	
  MainMenuLogo                      = "menu_logo.tga"
  MainMenuLogoAdditive              = "false"
  MainMenuLogoRandomize             = "false"
  MainMenuLogoRandomizeNum 	        = "4"
  MainMenuLogoRelativeSizeUniform   = "0.8"
    
  PauseMenuUseMainMenuScene         = "false"
  PauseMenuOverlayMoveTime          = "0.4"

  TopMenuFontColor                  = "0.6 0.59 0.55 1"
  TopMenuFontHighlightColor         = "0.8 0.79 0.75 1"
  ...
/>
```

* ```MainMenuLogo```: alternative naming. ```MenuLogo``` is still read for a fall-back and both define the main menu logo graphic file.
* ```MainMenuLogoAdditive```: a boolean variable to control whether the main menu logo will render as additive.
* ```MainMenuLogoRelativeSizeUniform```: uniformly scales the logo to preserve its aspect ratio. This feature is only used if this attribute is set to a number higher than ```0.0```. Otherwise the original ```MainMenuLogoRelativeSize``` values are used to scale the main menu logo.
* ```MainMenuLogoRandomize```: enables random main menu logos. Randomization occurs every time the player returns to the main menu screen.
  * ```MainMenuLogoRandomizeNum``` sets the maximum randomization index. This value must be greater than ```1``` and randomization must be enabled. The game loads random logos by adding a numerical suffix to the supplied main menu logo:  
  ```MainMenuLogoRandomizeNum = "4"``` → <u>logo.tga</u> → <u>logo_1.tga</u>/<u>logo_2.tga</u>/ <u>logo_3.tga</u>/ <u>logo_4.tga</u>.
* ```PauseMenuUseMainMenuScene```: allows rendering the 3D main menu scene as the background for the pause menu.
* ```PauseMenuOverlayMoveTime```: controls the animation speed of the newly loaded <u>graphics/main_menu/**pause_menu_gradient.tga**</u> gradient overlay for the pause menu.
* ```TopMenuFontColor```: defines the base color for main menu labels.
* ```TopMenuFontHighlightColor```: defines the focused color for main menu labels.

***************************************************
# Polished pre-menu
**Keyword(s):** Misc, UI

## Impact
* Modders can customize fonts for the pre-menu screen.
* Replaced the old _continue_ button with a proper [button prompt](#revamped-input-icon-rendering).

## Info
### Font customization
New ```Font``` field defines what font to use inside a particular pre-menu screen section:

```xml
<Section ... >
  <Text 
    ...
    Font="loadscreen/loading/loadscreen_loading.fnt" 
    ... 
    />
</Section>
```

### Continue prompt
The ```Section``` element now contains new variables to control the new _continue prompt_ visibility and properties:
```xml
<Section
  ...
  ShowPressToContinueText="true"
  PressToContinueTextFontSize="72 72"
  PressToContinueTextFont="loadscreen/loading/loadscreen_loading.fnt"
  PressToContinueTextFontColor="0.5 0.5 0.5 1.0" 
  ... >

  <Text 
    ...
  />

</Section>
```

***************************************************
# Project Auto-saves
**Keyword(s):** Editors, Modding

## Impact
* Editors auto-save/back-up in intervals.

## Info
Modders can control the interaval in the _Options_ window under _General_ using ```Auto-save interval (minutes)```.  

In the same tab, ```Max auto-saves``` controls the maximum amount of autosaves _per project_. If set to certain number, such as 5, a specific .MAP project will be able to create 5 auto-saves. Another .MAP project will be able create another 5.

### Usage
If something should go wrong with the current project (corruption, deletion, or an irreversible mistake), locate the <u>documents/HLP2.0/Temp/**\_hplbackup**</u> folder. It contains all your auto-saved back-ups. Alternatively, use the new main menu _Backups_ item (File → Backups) to open the folder automatically in the explorer.  

***************************************************
# Updated Entity Visibility Toggles
**Keyword(s):** Rendering, Editors, Modding, UI, Accessibility

## Impact
* Modders can choose to hide invisible meshes such as _block boxes_.
* Modders can choose to hide fog rendered by _fog areas_.

## Info
Added a new setting under the editors' _Rendering_ tab in the _Options_ window, '_Render Invisible_'. When set to ```false```, invisible meshes, such as _block boxes_ will no longer render.

Fixed the _Render Fog_ setting in the same tab and window, which only hid _global fog_, not fog from _fog areas_.

***************************************************
# Entity Widgets Visibility Toggle
**Keyword(s):** Misc, Editors, Modding, UI, Accessibility

## Impact
* Modders can toggle individual entity widgets' visibility.

## Info
Added a new _Widgets_ sub-menu for the _View_ main menu in editor viewports. Modders can click individual entity types, such as *lights*, *billboards*, *sounds*, *joints*, *bones*, etc. to disable their icon without making the actual entity invisible when editing.

This feature is available for the Entity and Level editors. Since each has different set of entity types, the _Widgets_ menu for each is updated based on supported entities icons.

***************************************************
# Shared Editor Settings
**Keyword(s):** Misc, Editors

## Impact
* Using the new '_Apply to all editors_' button in the editor _options_ window under the _General_ tab, modders can apply the current editor settings to all editors.

***************************************************
# Editor Personalization Options Tab
**Keyword(s):** Misc, Editors, UI

## Impact
* Added a new _Personalization_ tab for editors' _options_ window:
  * modders can change the GUI skin,
  * background color (now properly serialized),
  * grid color,
  * grid size,
  * and grid line thickness.

***************************************************
# Billboards Snap Up
**Keyword(s):** Misc, Engine, Rendering

## Impact
* Modders can force billboards to snap to the world's _up_ direction.

## Info
Useful for fire or candle flame billboards. Independent from the parent entity's rotation, the billboard will always follow the world's up direction.

Toggle in the billboard's _Billboard_ tab under ```Snap Up```.

***************************************************
# Light Flicker Synchronization
**Keyword(s):** Misc, Game, Engine, Modding

## Impact
* Modders can synchronize flicker across multiple lights.

## Info
Filling out ```Sync. light name``` in the _Flicker_ tab with another light's name synchronizes its flicker with that light. Note that this is not just copying flicker settings; instead, the flicker is updated every frame based on the _master light_.

Entity child lights can also be _master lights_. The syntax for this is ```(entity name)_(light name)```, for example: ```candle_floor_1_SpotLight_1```.

Additional variables:
* ```Sync. Use on Color```: whether to inherit the color of the master light.
* ```Sync. Use on Radius```: whether to inherit the radius of the master light.

### Notes
Chains do not work. _A master light_ musn't also be a _slave light_. Examples:  

* **Doesn't work**  
Light 1 → Light 2 → Light 3

* **Works**  
Light 1 → Light 3 and Light 2 → Light 3

***************************************************
# Removed Linear Falloff Map Dependency
**Keyword(s):** Game, Engine, Rendering

## Impact
* The engine and the game no longer require <u>core_falloff_linear.png</u>.

## Info
The <u>core_falloff_linear.png</u> is no longer loaded by the engine: the light shader is expected to calculate the linear gradient procedurally for higher precision and one less dependency.

***************************************************
# Dynamic Sensitivity for Scale Tool
**Keyword(s):** Misc, Editors

## Impact
* The _scale tool's_ sensitivity (how much mouse movement it takes to scale an object) is affected by how zoomed-in/-out the user is. 
  * Zooming in closely gives greater precision over scaling;
  * zooming out scales objects faster.

***************************************************
# GUI Changes
**Keyword(s):** Misc, Editors, Engine

## Impact
* Changed UI widgets positions, grouping, size and naming for editors.
* Changed UI rendering of all entity wrappers for editors.
* Expanded GUI skins.

## Info
### Removed '...selected' icon graphic dependency
Separate 'selected' icon graphics (e.g, <u>BillboardAreaSelected.tga</u>, <u>BillboardLightPointSelected.tga</u>, <u>BillboardJointBallSelected.tga</u>) for entity type widgets are no longer needed.  

The effect is achieved through a second layered additive pass.

### Invertable graphics
When a skin specific graphic is loaded, an alternative texture is searched for with an ```_invertable``` suffix.  

<u>editmode_entities.tga</u> → <u>editmode_entities_invertable.tga</u>   

When found, a logic is enabled that sets the icon's color to black when hovered-over.

### Skin-specific graphics
Editors now search for skin-specific graphics. Instead of the hardcoded <u>editor/gui</u> directory, a skin-specific one is now constructed. The editor uses the current skin's (.SKIN) file name, strips the extension and loads graphics from there:  
<u>gui_default.skin</u> → <u>editor/gui_default</u>  
<u>gui_default_2.0.skin</u> → <u>editor/gui_default_2.0</u>

### Optional native operating system cursors
When custom cursor definitions are omitted, the skin renders the native OS cursors:

```xml
<GuiSkin>
  ...
  <GfxElements>
    ...
    <!-- if not present, system cursors are used. -->
    <Gfx type="PointerNormal" .../>
    <Gfx type="PointerText" .../>
    ...
  </GfxElements>
    ...
</GuiSkin>
```

#### Used operating system cursor types
| Cursor | SLD2 | Usage |
| -- | -- | -- |
Text cursor (I-beam) | ```SDL_SYSTEM_CURSOR_IBEAM``` | Text boxes |
Normal arrow cursor | ```SDL_SYSTEM_CURSOR_ARROW``` | Default |
Pointing hand | ```SDL_SYSTEM_CURSOR_HAND``` | Large buttons and checkboxes |
Move cursor | ```SDL_SYSTEM_CURSOR_SIZEALL``` | Editor viewport camera movement 

### Additional attributes
Introduced some attributes for skin customization:
```xml
<Attributes>
  ...
  <Attribute type="FrameSliderWidth" value="18" scalable="true"/>
  <Attribute type="GeneralBackgroundColor" value="0.066 0.066 0.066"/>
  <Attribute type="ButtonHoverInvertTextColor" value="1"/>
  <Attribute type="ButtonHoverArrowSetColor" value="0 0 0"/>
  <Attribute type="WindowCrossHoverSetColor" value="0.0 0 0"/>
  <Attribute type="MenuItemArrowHoverSetColor" value="0 0 0"/>
  <Attribute type="MenuCheckedHoverSetColor" value="0 0 0"/>
  ...
</Attributes>
```
Also mind the new [```scalable``` property](#scalable-skin-attributes).

### Anchored tooltips
Tooltips now follow the mouse.

### Custom Skins
* Modders can change the skin of their editors under the new [personalization tab](#editor-personalization-options-tab) in the _options_ window.
* Modders can change the skin of the debug menu for the game using the newly read ```DebugMenuSkin``` string variable located in the ```Main``` category of the <u>main_settings.cfg</u> configuration file.
```xml
<Main 
  ...
  DebugMenuSkin = "gui_default_2.0.skin"
  ...
/>
```

***************************************************
# New Script Functions Names List

* ```CreateAchievement```
* ```GetAchievementKey```
* ```GetAchievementUnlocked```
* ```GetDifficulty```
* ```GetDifficultyString```
* ```SetDifficulty```
* ```SetDifficultyString```
* ```RandSetSeed```
* ```GetCurrentMapName```
* ```SetSkyBoxColorHex```
* ```FadeSkyBoxColor```
* ```FadeSkyBoxColorHex```
* ```GetSkyboxColorA```
* ```GetSkyboxColorR```
* ```GetSkyboxColorG```
* ```GetSkyboxColorB```
* ```SetFogColorHex```
* ```FadeFogColor```
* ```FadeFogColorHex```
* ```SetFogColorHSB```
* ```FadeFogColorHSB```
* ```FadeFogProperties```
* ```GetFogStart```
* ```GetFogEnd```
* ```GetFogFalloffExp```
* ```GetFogColorA```
* ```GetFogColorR```
* ```GetFogColorG```
* ```GetFogColorB```
* ```GetFogHue```
* ```GetFogSaturation```
* ```GetFogBrightness```
* ```FadeColorBalance```
* ```SetupOneShotLoadScreen```
* ```GetPlayerInDarkness```
* ```ShowScreenImage```
* ```GetDebugFlashbacksDisabled```
* ```GetPlayerCrouching```
* ```GetPlayerRunning```
* ```GetPlayerLeaning```
* ```GetPlayerJumping```
* ```GetPlayerYaw```
* ```GetPlayerPitch```
* ```GetPlayerYawWithinRange```
* ```GetPlayerSanityCollapseCount```
* ```MovePlayerRight```
* ```SetPermaDeathActive```
* ```GetPermaDeathActive```
* ```SetPlayerLookAtDisabled```
* ```SetPlayerLeanDisabled```
* ```SetPlayerRunDisabled```
* ```StartChestMessage```
* ```GetPlayerSeenByEnemy```
* ```GetPlayerWasDetected```
* ```ResetPlayerWasDetected```
* ```OpenNote```
* ```RemoveNote```
* ```RemoveAllNotes```
* ```OpenDiary```
* ```RemoveDiary```
* ```ResetDiary```
* ```RemoveAllDiaries```
* ```ResetAllDiaries```
* ```HasNote```
* ```HasDiary```
* ```CompleteAllQuests```
* ```RemoveAllItems```
* ```SetTinderboxes```
* ```AddTinderboxes```
* ```GetTinderboxes```
* ```GetOilPotions```
* ```GetSanityPotions```
* ```GetHealthPotions```
* ```SetCoins```
* ```AddCoins```
* ```GetCoins```
* ```SetParticleSystemColor```
* ```SetParticleSystemColorHex```
* ```GetParticleSystemColorR```
* ```GetParticleSystemColorG```
* ```GetParticleSystemColorB```
* ```GetParticleSystemColorA```
* ```GetParticleSystemColorHex```
* ```SetParticleSystemPos```
* ```GetParticleSystemPosX```
* ```GetParticleSystemPosY```
* ```GetParticleSystemPosZ```
* ```SetParticleSystemAffectedByLightsDisabled```
* ```DestroyParticleSystemInstantly```
* ```SetLightPos```
* ```GetLightPosX```
* ```GetLightPosY```
* ```GetLightPosZ```
* ```GetLightVisible```
* ```GetLightColorHex```
* ```GetLightColorR```
* ```GetLightColorG```
* ```GetLightColorB```
* ```GetLightColorA```
* ```GetLightRadius```
* ```GetLightHue```
* ```GetLightSaturation```
* ```GetLightBrightness```
* ```FadeLightToHex```
* ```FadeLightToHSB```
* ```SetLightGobo```
* ```GetEntityActive```
* ```GetEntityVisible```
* ```GetEntityCount```
* ```GetEntitySeenByPlayer```
* ```SetEntityRot```
* ```GetEntityRotX```
* ```GetEntityRotY```
* ```GetEntityRotZ```
* ```PlaceEntityAtEntityRelative```
* ```RemoveEntityPlayerLookAtCallback```
* ```AddEntityPlayerInteractCallback```
* ```RemoveEntityPlayerInteractCallbacks```
* ```GetPropNameCollidingWithEntity```
* ```SetSubItemTypeName```
* ```SetNoteDiaryText```
* ```GetSwingDoorOpenAmount```
* ```SetSwingDoorOpenAmount```
* ```GetWheelAngle```
* ```GetWheelMinLimit```
* ```GetWheelMaxLimit```
* ```GetWheelStuckState```
* ```SetWheelMinLimit```
* ```SetWheelMaxLimit```
* ```MoveLeverToState```
* ```SetEnemyAgitation```
* ```GetEnemyAgitation```
* ```SetEnemyMapLeaveDespawnDisabled```
* ```SetEnemyAutoRemoveAtPathEndDisabled```
* ```SetEnemyAutoRemoveOutOfRangeDisabled```
* ```SetEnemyActivationDistance```
* ```SetEnemyActive```
* ```SetEnemyActiveExt```
* ```SetEnemyEnabledSoundDisabled```
* ```SetEnemyEnabledSoundMinMaxDist```
* ```SetEnemyHuntMusicDisabled```
* ```SetEnemySearchMusicDisabled```
* ```SetEnemyDangerMusicDisabled```
* ```SetEnemyTerrorSoundDisabled```
* ```ClearEnemyMemory```
* ```StartEnemyLookAt```
* ```StopEnemyLookAt```
* ```GetEnemySeenByPlayer```
* ```SetBodyRot```
* ```GetBodyRotX```
* ```GetBodyRotY```
* ```GetBodyRotZ```
* ```SetBodyPos```
* ```GetBodyPosX```
* ```GetBodyPosY```
* ```GetBodyPosZ```
* ```MoveRopeToLength```
* ```MoveRopeToState```
* ```MathDist3D```
* ```MathDist2D```
* ```MathDist3DSqr```
* ```MathDist2DSqr```
* ```MathDegToRad```
* ```MathRadToDeg```
* ```MathYawFrom2D```
* ```MathPitchFromTwoPoints```
* ```IsKeyDown```
* ```GetPlayTime```
* ```GetLocalTimeSeconds```
* ```GetLocalTimeMinutes```
* ```GetLocalTimeHours```
* ```ColorHexToRed```
* ```ColorHexToGreen```
* ```ColorHexToBlue```
* ```ColorHexToAlpha```
* ```ColorToHexRGBA```
* ```ColorToHexRGB```
* ```FloatToHexRGBA```
* ```FloatToHexRGB```

***************************************************
# Table of Contents
- [Variable Timestep](#variable-timestep)
  - [Impact](#impact)
  - [Info](#info)
- [Shadow Softness](#shadow-softness)
  - [Impact](#impact-1)
  - [Info](#info-1)
- [Expanded the SSAO Shader](#expanded-the-ssao-shader)
  - [Impact](#impact-2)
  - [Info](#info-2)
- [Rewrote the Bloom Post Effect Shader](#rewrote-the-bloom-post-effect-shader)
  - [Impact](#impact-3)
  - [Info](#info-3)
    - [Referenced files](#referenced-files)
- [Expanded the Color Conversion Post Effect \& Added Color Balance](#expanded-the-color-conversion-post-effect--added-color-balance)
  - [Impact](#impact-4)
  - [Info](#info-4)
- [Color Grade Post Effect Shader](#color-grade-post-effect-shader)
  - [Impact](#impact-5)
  - [Info](#info-5)
- [FXAA Post Effect Shader](#fxaa-post-effect-shader)
  - [Impact](#impact-6)
  - [Info](#info-6)
- [Gaussian Blur Post Effect Shader](#gaussian-blur-post-effect-shader)
  - [Impact](#impact-7)
  - [Info](#info-7)
- [Expanded the ImageTrail Post Effect Shader](#expanded-the-imagetrail-post-effect-shader)
  - [Impact](#impact-8)
  - [Info](#info-8)
- [Lens Distortion Post Effect Shader](#lens-distortion-post-effect-shader)
  - [Impact](#impact-9)
  - [Info](#info-9)
- [Sharpen Post Effect Shader.](#sharpen-post-effect-shader)
  - [Impact](#impact-10)
  - [Info](#info-10)
- [sRGB Rendering Pipeline](#srgb-rendering-pipeline)
  - [Impact](#impact-11)
  - [Info](#info-11)
- [High Dynamic Range (HDR) Rendering](#high-dynamic-range-hdr-rendering)
  - [Impact](#impact-12)
  - [Info](#info-12)
    - [Tone mapping \& exposure](#tone-mapping--exposure)
    - [Color picker](#color-picker)
    - [Illumination and cubemap textures](#illumination-and-cubemap-textures)
- [Soft Box Light Edges](#soft-box-light-edges)
  - [Impact](#impact-13)
  - [Info](#info-13)
- [Water Depth Sampling](#water-depth-sampling)
  - [Impact](#impact-14)
  - [Info](#info-14)
    - [Fading](#fading)
    - [Foam](#foam)
- [Lights Affect Transparent Objects](#lights-affect-transparent-objects)
  - [Impact](#impact-15)
  - [Info](#info-15)
    - [Notes](#notes)
- [Soft Transparent Objects](#soft-transparent-objects)
  - [Impact](#impact-16)
  - [Info](#info-16)
- [Transparent Shadow Casters](#transparent-shadow-casters)
  - [Impact](#impact-17)
  - [Info](#info-17)
- [Deferred Skybox](#deferred-skybox)
  - [Impact](#impact-18)
  - [Notes](#notes-1)
- [Extended Fog Shader](#extended-fog-shader)
  - [Impact](#impact-19)
  - [Info](#info-18)
    - [Low frequency noise](#low-frequency-noise)
    - [High frequency noise](#high-frequency-noise)
- [Separate Environment Map Composite Shader](#separate-environment-map-composite-shader)
  - [Impact](#impact-20)
  - [Info](#info-19)
- [Illumination Texture Affected by Light Level](#illumination-texture-affected-by-light-level)
  - [Impact](#impact-21)
- [Accelerated Line Rendering](#accelerated-line-rendering)
  - [Impact](#impact-22)
  - [Info](#info-20)
- [Automatic Custom Resources](#automatic-custom-resources)
  - [Impact](#impact-23)
  - [Info](#info-21)
- [Added GLTF/GLB support](#added-gltfglb-support)
  - [Impact](#impact-24)
  - [Info](#info-22)
- [Sound Effects](#sound-effects)
  - [Impact](#impact-25)
  - [Info](#info-23)
    - [Reverb](#reverb)
    - [HRTF](#hrtf)
    - [Occlusion](#occlusion)
- [Extended Scripting](#extended-scripting)
  - [Impact](#impact-26)
  - [Info](#info-24)
    - [New script functions](#new-script-functions)
    - [Scripting documentation](#scripting-documentation)
      - [1. Info](#1-info)
      - [2. Generating the files](#2-generating-the-files)
    - [No script fatal error](#no-script-fatal-error)
    - [On item action callback](#on-item-action-callback)
    - [On update callback](#on-update-callback)
    - [Include directive](#include-directive)
- [Extended Setting Options](#extended-setting-options)
  - [Impact](#impact-27)
  - [Info](#info-25)
    - [Restart Prompt](#restart-prompt)
    - [Game](#game)
      - [Crosshair compensation](#crosshair-compensation)
      - [Crosshair type](#crosshair-type)
      - ['Item picked up' message style](#item-picked-up-message-style)
      - [Animated subtitles](#animated-subtitles)
    - [Graphics](#graphics)
      - [Display mode](#display-mode)
      - [Field of View Multiplier](#field-of-view-multiplier)
      - [Shadows](#shadows)
      - [Motion blur](#motion-blur)
      - [Transparency quality](#transparency-quality)
      - [Sharpness slider](#sharpness-slider)
      - [Fog dithering toggle](#fog-dithering-toggle)
      - [Light source shadows](#light-source-shadows)
    - [Input](#input)
      - [Input smoothing](#input-smoothing)
      - [Deadzone slider](#deadzone-slider)
      - [Gamepad icons choice](#gamepad-icons-choice)
      - [Toggle run](#toggle-run)
    - [Sound](#sound)
      - [Voice volume slider](#voice-volume-slider)
      - [Music volume slider](#music-volume-slider)
      - [Reverb, HRTF, and occlusion](#reverb-hrtf-and-occlusion)
        - [Reverb option](#reverb-option)
        - [HRTF option](#hrtf-option)
        - [Occlusion option](#occlusion-option)
- [Improved Gamepad Features](#improved-gamepad-features)
  - [Impact](#impact-28)
  - [Info](#info-26)
    - [Fixed movement](#fixed-movement)
    - [Fixed diagonal look snapping](#fixed-diagonal-look-snapping)
    - [Aim assist](#aim-assist)
    - [Object rotating](#object-rotating)
    - [Running](#running)
    - [Fixed button binding](#fixed-button-binding)
    - [Fixed gamepad UI navigation](#fixed-gamepad-ui-navigation)
    - [Adjusted inventory controls](#adjusted-inventory-controls)
    - [Input icons](#input-icons)
    - [Smoothing](#smoothing)
    - [Deadzone](#deadzone)
- [Difficulty Levels](#difficulty-levels)
  - [Impact](#impact-29)
  - [Info](#info-27)
    - [Dynamic language entries](#dynamic-language-entries)
    - [Hard flashbacks](#hard-flashbacks)
    - [Hard enemies](#hard-enemies)
    - [Sounds heard by enemies](#sounds-heard-by-enemies)
    - [Enemy glow](#enemy-glow)
    - [Item randomization](#item-randomization)
    - [Inventory player status visibility](#inventory-player-status-visibility)
    - [Quest logs](#quest-logs)
    - [Hard light source](#hard-light-source)
    - [Interactions](#interactions)
    - [Hard saving](#hard-saving)
      - [Resume saves](#resume-saves)
      - [Check point saves](#check-point-saves)
    - [Hard death](#hard-death)
    - [Variable ambient light](#variable-ambient-light)
    - [Hard healing](#hard-healing)
    - [Hard bleeding](#hard-bleeding)
    - [Hard damage splat](#hard-damage-splat)
    - [Item props highlighting](#item-props-highlighting)
    - [Custom Hard Difficulty General Load Screen Image](#custom-hard-difficulty-general-load-screen-image)
- [Extended Game Configuration](#extended-game-configuration)
  - [Impact](#impact-30)
  - [Info](#info-28)
    - [Character body move to mouse multipliers](#character-body-move-to-mouse-multipliers)
    - [Player movement](#player-movement)
    - [Player hands](#player-hands)
    - [Action roll](#action-roll)
    - [Player darkness ambient light](#player-darkness-ambient-light)
    - [Player fears](#player-fears)
    - [Automatic sanity boosts](#automatic-sanity-boosts)
    - [Health flash](#health-flash)
    - [Flashback flash](#flashback-flash)
    - [Item prop highlight rendering](#item-prop-highlight-rendering)
    - [Modern crosshair type](#modern-crosshair-type)
    - [Hand object name](#hand-object-name)
    - [Base game music volume](#base-game-music-volume)
- [Expanded Game Debugging](#expanded-game-debugging)
  - [Impact](#impact-31)
  - [Info](#info-29)
    - [Script output](#script-output)
    - [Game info](#game-info)
    - [Performance info](#performance-info)
    - [Player info](#player-info)
    - [Script debug](#script-debug)
    - [Difficulty setting](#difficulty-setting)
    - [Game restart](#game-restart)
    - [Optional game reset](#optional-game-reset)
    - [Cross-mod map loading](#cross-mod-map-loading)
      - [Notes](#notes-2)
    - [Fly Camera](#fly-camera)
    - [Slow motion](#slow-motion)
    - [Game testing](#game-testing)
    - [Developer mode](#developer-mode)
    - [Bonus](#bonus)
      - [Faster physics debug rendering](#faster-physics-debug-rendering)
- [User Mods Changes](#user-mods-changes)
  - [Impact](#impact-32)
  - [Info](#info-30)
    - [Mod type differentiation](#mod-type-differentiation)
    - [Local custom stories](#local-custom-stories)
    - [Hiding custom stories](#hiding-custom-stories)
    - [Optional difficulty levels](#optional-difficulty-levels)
      - [Full conversions](#full-conversions)
      - [Custom stories](#custom-stories)
- [Polished Save Files](#polished-save-files)
  - [Impact](#impact-33)
  - [Info](#info-31)
    - [Formatting](#formatting)
    - [Save types](#save-types)
      - [Auto saves](#auto-saves)
      - [Flashback saves](#flashback-saves)
      - [Manual saves](#manual-saves)
      - [Hard difficulty saves](#hard-difficulty-saves)
- [Updated Enemies](#updated-enemies)
  - [Impact](#impact-34)
  - [Info](#info-32)
    - [Agitation system](#agitation-system)
    - [More specific detection](#more-specific-detection)
    - [Enemy memory](#enemy-memory)
    - [Backtracking](#backtracking)
    - [Player tracking](#player-tracking)
    - [Advanced investigation](#advanced-investigation)
    - [Dynamic startle](#dynamic-startle)
    - [Repositioning](#repositioning)
    - [Door handling](#door-handling)
    - [Head tracking](#head-tracking)
    - [Distraction awareness](#distraction-awareness)
    - [Light detection](#light-detection)
    - [Object detection](#object-detection)
    - [Player collision handling](#player-collision-handling)
    - [Enemy glow](#enemy-glow-1)
    - [Gameplay visibility](#gameplay-visibility)
    - [State management](#state-management)
    - [Extended debug](#extended-debug)
    - [Implemented patrol animation](#implemented-patrol-animation)
    - [Fixed sight range bug](#fixed-sight-range-bug)
    - [Fixed break door state omniscience bug](#fixed-break-door-state-omniscience-bug)
    - [Fixed flinching](#fixed-flinching)
    - [Enemy sound data](#enemy-sound-data)
    - [Alternative notice sound](#alternative-notice-sound)
    - [Restored search variables](#restored-search-variables)
    - [Food selection](#food-selection)
- [Revamped Input Icon Rendering](#revamped-input-icon-rendering)
  - [Impact](#impact-35)
  - [Info](#info-33)
    - [Icons rendering](#icons-rendering)
    - [Added mouse icons](#added-mouse-icons)
    - [Added keyboard icons](#added-keyboard-icons)
    - [Added alternative gamepad icons](#added-alternative-gamepad-icons)
- [User Interface Scaling](#user-interface-scaling)
  - [Impact](#impact-36)
  - [Info](#info-34)
    - [Scalable skin attributes](#scalable-skin-attributes)
    - [Editors UI Scaling](#editors-ui-scaling)
    - [Game UI Scaling](#game-ui-scaling)
    - [Game HUD Scaling](#game-hud-scaling)
- [Updated Color Picker](#updated-color-picker)
  - [Impact](#impact-37)
  - [Info](#info-35)
    - [HDR Handling](#hdr-handling)
    - [Manual vector input](#manual-vector-input)
    - [Alpha visualization](#alpha-visualization)
    - [Tabbable inputs](#tabbable-inputs)
- [Shapes to Body Attachment](#shapes-to-body-attachment)
  - [Impact](#impact-38)
  - [Info](#info-36)
- [Open Folder Menu Option](#open-folder-menu-option)
  - [Impact](#impact-39)
  - [Info](#info-37)
- [Project/Mod Creator](#projectmod-creator)
  - [Impact](#impact-40)
  - [Info](#info-38)
    - [Project templates](#project-templates)
    - [Project inputs](#project-inputs)
    - [Project directories](#project-directories)
    - [Project files](#project-files)
- [Automatic Script File](#automatic-script-file)
  - [Impact](#impact-41)
  - [Info](#info-39)
- [Open Editor Options](#open-editor-options)
  - [Impact](#impact-42)
  - [Info](#info-40)
- [Save Folder Creation](#save-folder-creation)
  - [Impact](#impact-43)
- [Fixed Sepia Post Effect Save/Load State](#fixed-sepia-post-effect-saveload-state)
  - [Impact](#impact-44)
  - [Info](#info-41)
- [Fixed Jarring Crouch Transition](#fixed-jarring-crouch-transition)
  - [Impact](#impact-45)
  - [Info](#info-42)
- [Fixed Missing Maximum Leave Linear Speed Implementation for Interact Grab State](#fixed-missing-maximum-leave-linear-speed-implementation-for-interact-grab-state)
  - [Impact](#impact-46)
  - [Info](#info-43)
- [Fixed Missing Move Speed Multipliers in Interact Push State](#fixed-missing-move-speed-multipliers-in-interact-push-state)
  - [Impact](#impact-47)
  - [Info](#info-44)
- [Fixed Missing Prop Particle System Property Loading](#fixed-missing-prop-particle-system-property-loading)
  - [Impact](#impact-48)
  - [Info](#info-45)
- [Fixed Unwanted Surface Effects for Liquid Areas](#fixed-unwanted-surface-effects-for-liquid-areas)
  - [Impact](#impact-49)
  - [Info](#info-46)
- [Fixed Ignored Mouse Inputs at Low Sensitivity](#fixed-ignored-mouse-inputs-at-low-sensitivity)
  - [Impact](#impact-50)
  - [Info](#info-47)
- [Fixed 'Stop Player Spawn Particle System' Function](#fixed-stop-player-spawn-particle-system-function)
  - [Impact](#impact-51)
- [Fixed 'Insanity Event Is Active' Function](#fixed-insanity-event-is-active-function)
  - [Impact](#impact-52)
- [Fixed Render Particle Systems and Lights Setting](#fixed-render-particle-systems-and-lights-setting)
  - [Impact](#impact-53)
  - [Info](#info-48)
- [Fixed Light Source Hand Object Draw Lag](#fixed-light-source-hand-object-draw-lag)
  - [Impact](#impact-54)
  - [Info](#info-49)
- [Fixed Dysfunctional Demo Screen](#fixed-dysfunctional-demo-screen)
  - [Impact](#impact-55)
  - [Info](#info-50)
- [Fixed Options Window Hints Focus Bug](#fixed-options-window-hints-focus-bug)
  - [Impact](#impact-56)
- [Fixed Custom Crosshairs](#fixed-custom-crosshairs)
  - [Impact](#impact-57)
  - [Info](#info-51)
- [Fixed Slime Types](#fixed-slime-types)
  - [Impact](#impact-58)
  - [Info](#info-52)
- [Fixed Potential Map Load Crash](#fixed-potential-map-load-crash)
  - [Impact](#impact-59)
- [Swing Doors](#swing-doors)
  - [Impact](#impact-60)
- [Level Doors](#level-doors)
  - [Impact](#impact-61)
  - [Info](#info-53)
    - [Missing map crash](#missing-map-crash)
    - [Interaction effects](#interaction-effects)
    - [Map load interaction fix](#map-load-interaction-fix)
- [Fixed Flashback Skipping](#fixed-flashback-skipping)
  - [Impact](#impact-62)
  - [Info](#info-54)
    - [Flashback saves](#flashback-saves-1)
    - [Intentional skipping](#intentional-skipping)
- [Fixed Outdated Custom Story Images](#fixed-outdated-custom-story-images)
  - [Impact](#impact-63)
- [Fixed Axis Particle Spinning](#fixed-axis-particle-spinning)
  - [Impact](#impact-64)
- [Fixed Death Particles](#fixed-death-particles)
  - [Impact](#impact-65)
  - [Info](#info-55)
- [Fixed Particle Physics Crash](#fixed-particle-physics-crash)
  - [Impact](#impact-66)
  - [Info](#info-56)
- [Fixed Incorrectly Rendered Materials on Particles](#fixed-incorrectly-rendered-materials-on-particles)
  - [Impact](#impact-67)
  - [Info](#info-57)
- [Fixed Potential Buffer Overflow](#fixed-potential-buffer-overflow)
  - [Impact](#impact-68)
  - [Info](#info-58)
- [Fixed Planes Shadow Preview](#fixed-planes-shadow-preview)
  - [Impact](#impact-69)
- [Fixed Dysfunctional Shadows Affect Static/Dynamic Selection](#fixed-dysfunctional-shadows-affect-staticdynamic-selection)
  - [Impact](#impact-70)
  - [Info](#info-59)
- [Fixed Water Planes and Transparents Rendered in Fog Areas](#fixed-water-planes-and-transparents-rendered-in-fog-areas)
  - [Impact](#impact-71)
  - [Info](#info-60)
- [Fixed Planes Parallax Rendering](#fixed-planes-parallax-rendering)
  - [Impact](#impact-72)
- [Fixed Affect Billboards Variable](#fixed-affect-billboards-variable)
  - [Impact](#impact-73)
  - [Info](#info-61)
- [Fixed Extreme Focus Zoom](#fixed-extreme-focus-zoom)
  - [Impact](#impact-74)
  - [Info](#info-62)
- [Fixed Numerical Text Box Bounds](#fixed-numerical-text-box-bounds)
  - [Impact](#impact-75)
- [Fixed Decal Material Change](#fixed-decal-material-change)
  - [Impact](#impact-76)
- [Changed Random Color Generation](#changed-random-color-generation)
  - [Impact](#impact-77)
  - [Info](#info-63)
- [Non-LT Cam Grid Stick](#non-lt-cam-grid-stick)
  - [Impact](#impact-78)
- ['Run' Main Menu Item](#run-main-menu-item)
  - [Impact](#impact-79)
  - [Info](#info-64)
    - [Start map item](#start-map-item)
    - [View map item](#view-map-item)
    - [Edit script item](#edit-script-item)
- [New Editor Shortcuts](#new-editor-shortcuts)
  - [Impact](#impact-80)
  - [Info](#info-65)
    - [Multiselect](#multiselect)
    - [Decal rotation](#decal-rotation)
    - [Selection \& Deselect](#selection--deselect)
    - [Running](#running-1)
    - [Grid height](#grid-height)
    - [Entity Editor](#entity-editor)
    - [Level Editor](#level-editor)
    - [Particle Editor](#particle-editor)
    - [List Item Selection](#list-item-selection)
- [Updated Object Browser](#updated-object-browser)
  - [Impact](#impact-81)
  - [Info](#info-66)
    - [String search](#string-search)
    - [Inline thumbnails \& info](#inline-thumbnails--info)
    - [Object paths](#object-paths)
    - [Expandable categories](#expandable-categories)
- [Touched up List Boxes](#touched-up-list-boxes)
  - [Impact](#impact-82)
- [Text Box Math](#text-box-math)
  - [Impact](#impact-83)
- [Pre-creation Variables](#pre-creation-variables)
  - [Impact](#impact-84)
  - [Info](#info-67)
    - [New pre-creation variables](#new-pre-creation-variables)
    - [Consistent scale pre-creation values](#consistent-scale-pre-creation-values)
- [Text Box Code Snippets](#text-box-code-snippets)
  - [Impact](#impact-85)
  - [Info](#info-68)
    - [Writing a code snippet](#writing-a-code-snippet)
    - [Code snippet example](#code-snippet-example)
- [Functional Windows Close Button](#functional-windows-close-button)
  - [Impact](#impact-86)
  - [Info](#info-69)
- [Static Object Colliders](#static-object-colliders)
  - [Impact](#impact-87)
  - [Info](#info-70)
    - [Character colliders](#character-colliders)
    - [Material handling](#material-handling)
    - [Surface thickness](#surface-thickness)
    - [Rare crash fix](#rare-crash-fix)
- [Item Nodes](#item-nodes)
  - [Impact](#impact-88)
  - [Info](#info-71)
    - [Type selection and distance](#type-selection-and-distance)
      - [Randomizable item types](#randomizable-item-types)
    - [Item fit check](#item-fit-check)
    - [Minimum difficulty](#minimum-difficulty)
    - [Entity randomization](#entity-randomization)
- [Multiple Interact Callbacks](#multiple-interact-callbacks)
  - [Impact](#impact-89)
  - [Info](#info-72)
- [Planar Reflections Performance](#planar-reflections-performance)
  - [Impact](#impact-90)
  - [Info](#info-73)
- [UI Sounds](#ui-sounds)
  - [Impact](#impact-91)
  - [Info](#info-74)
- [Field of View Details](#field-of-view-details)
  - [Impact](#impact-92)
- [Enhanced Chest and Coins](#enhanced-chest-and-coins)
  - [Impact](#impact-93)
  - [Info](#info-75)
    - [Script coin management](#script-coin-management)
    - [Inventory coins widget](#inventory-coins-widget)
    - [Removed magic numbers](#removed-magic-numbers)
    - [Expanded localization](#expanded-localization)
    - [Special callback](#special-callback)
      - [Special callback: ```abShowYesNo```](#special-callback-abshowyesno)
- [Journal Changes](#journal-changes)
  - [Impact](#impact-94)
  - [Info](#info-76)
    - [New variables](#new-variables)
    - [Difficulty gated mementos](#difficulty-gated-mementos)
- [Inventory Changes](#inventory-changes)
  - [Impact](#impact-95)
  - [Info](#info-77)
    - [Changed inventory contols](#changed-inventory-contols)
    - [Inventory widget focus bug](#inventory-widget-focus-bug)
    - [Optional coins widget](#optional-coins-widget)
    - [Oil widget refill animation](#oil-widget-refill-animation)
    - [Automatic grid centering](#automatic-grid-centering)
    - [Optional frame graphics](#optional-frame-graphics)
    - [Counter font](#counter-font)
    - [Difficulty gated player status](#difficulty-gated-player-status)
    - [Slot graphic](#slot-graphic)
    - [Maximum item type amounts](#maximum-item-type-amounts)
- [Expanded Message Handler](#expanded-message-handler)
  - [Impact](#impact-96)
  - [Info](#info-78)
    - ['Quest added' message](#quest-added-message)
      - [Conditional button prompt](#conditional-button-prompt)
    - [General game messages](#general-game-messages)
    - ['Item picked up' messages](#item-picked-up-messages)
      - [Legacy pick up message](#legacy-pick-up-message)
      - [HPL3-style pick up message](#hpl3-style-pick-up-message)
    - [Achievement messages](#achievement-messages)
- [Loading Screen](#loading-screen)
  - [Impact](#impact-97)
  - [Info](#info-79)
    - [Customization](#customization)
    - [One-shot load screens](#one-shot-load-screens)
    - [Hard general load screen image](#hard-general-load-screen-image)
- [Hints](#hints)
  - [Impact](#impact-98)
  - [Info](#info-80)
- [Subtitles](#subtitles)
  - [Impact](#impact-99)
  - [Info](#info-81)
    - [Subtitle text](#subtitle-text)
    - [Animated subtitles](#animated-subtitles-1)
- [Focus Text](#focus-text)
  - [Impact](#impact-100)
  - [Info](#info-82)
- [Player Death](#player-death)
  - [Impact](#impact-101)
  - [Info](#info-83)
    - [Customizable death screen text](#customizable-death-screen-text)
    - [Hard difficulty death](#hard-difficulty-death)
- [Player Movement](#player-movement-1)
  - [Impact](#impact-102)
  - [Info](#info-84)
    - [Removed unrealistic air strafing](#removed-unrealistic-air-strafing)
    - [Run toggling](#run-toggling)
    - [Fixed jump-spamming](#fixed-jump-spamming)
    - [New ladder climbing logic \& camera movement](#new-ladder-climbing-logic--camera-movement)
      - [Jumping on a ladder](#jumping-on-a-ladder)
      - [Crouching on a ladder](#crouching-on-a-ladder)
      - [Climbing a ladder](#climbing-a-ladder)
      - [Modified ladder camera movement](#modified-ladder-camera-movement)
    - [Fixed ladder fall damage immunity](#fixed-ladder-fall-damage-immunity)
      - [Knockback](#knockback)
    - [Crouch-jump bug](#crouch-jump-bug)
- [Player View](#player-view)
  - [Impact](#impact-103)
  - [Info](#info-85)
    - [Movement camera modifiers](#movement-camera-modifiers)
    - [Player hands modifiers](#player-hands-modifiers)
      - [Hand offset modifiers](#hand-offset-modifiers)
      - [Camera hands modifiers](#camera-hands-modifiers)
      - [Flicking](#flicking)
- [Updated Flash Effect](#updated-flash-effect)
  - [Impact](#impact-104)
  - [Info](#info-86)
- [Updated Hurt Effect](#updated-hurt-effect)
  - [Impact](#impact-105)
  - [Info](#info-87)
- [Improved Damage Splats](#improved-damage-splats)
  - [Impact](#impact-106)
  - [Info](#info-88)
    - [Customizable splat sizes](#customizable-splat-sizes)
    - [Customizable smear speed](#customizable-smear-speed)
    - [Customizable fade speed](#customizable-fade-speed)
      - [Hard difficulty fade speed](#hard-difficulty-fade-speed)
    - [Smoother smear](#smoother-smear)
    - [Acid splat](#acid-splat)
- [Local Achievement Handler](#local-achievement-handler)
  - [Impact](#impact-107)
  - [Info](#info-89)
    - [Achievement files](#achievement-files)
    - [Achievement window](#achievement-window)
    - [Creating \& using achievements](#creating--using-achievements)
      - [Achievement ideas](#achievement-ideas)
    - [Debugging achievements](#debugging-achievements)
- [Expanded Emotion Stones](#expanded-emotion-stones)
  - [Impact](#impact-108)
  - [Info](#info-90)
    - [Emotion stones as save points](#emotion-stones-as-save-points)
- [Touched-up Credits](#touched-up-credits)
  - [Impact](#impact-109)
  - [Info](#info-91)
    - [New variables](#new-variables-1)
    - [Custom codes](#custom-codes)
- [Optional Item Deletion After Pickup](#optional-item-deletion-after-pickup)
  - [Impact](#impact-110)
  - [Info](#info-92)
- [Enemy Step Sounds](#enemy-step-sounds)
  - [Impact](#impact-111)
  - [Info](#info-93)
- [Flashback Skip](#flashback-skip)
  - [Impact](#impact-112)
  - [Info](#info-94)
- [Variable Sanity \& Health Gain Flash Effect](#variable-sanity--health-gain-flash-effect)
  - [Impact](#impact-113)
- [Emotion Flash Effect](#emotion-flash-effect)
  - [Impact](#impact-114)
  - [Info](#info-95)
    - [Emotion flash effect customizability](#emotion-flash-effect-customizability)
- [Fear of Dark](#fear-of-dark)
  - [Impact](#impact-115)
  - [Info](#info-96)
- [Automatic Sanity Boosts](#automatic-sanity-boosts-1)
  - [Impact](#impact-116)
  - [Info](#info-97)
- [Polished Sanity Collapse](#polished-sanity-collapse)
  - [Impact](#impact-117)
  - [Info](#info-98)
- [Smoother Head Spin](#smoother-head-spin)
  - [Impact](#impact-118)
- [Critters](#critters)
  - [Impact](#impact-119)
  - [Info](#info-99)
    - [Critter damage](#critter-damage)
    - [Stop speed factor](#stop-speed-factor)
- [Lamp Prop Light Impulse](#lamp-prop-light-impulse)
  - [Impact](#impact-120)
  - [Info](#info-100)
- [Lamp Prop Self-Shadowing](#lamp-prop-self-shadowing)
  - [Impact](#impact-121)
  - [Info](#info-101)
- [Updated Particle Editor](#updated-particle-editor)
  - [Impact](#impact-122)
  - [Info](#info-102)
- [Extended Lamp Prop Light Connections](#extended-lamp-prop-light-connections)
  - [Impact](#impact-123)
  - [Info](#info-103)
    - [Multiple lights](#multiple-lights)
    - [Averaged color](#averaged-color)
    - [Connected lights initialize to black](#connected-lights-initialize-to-black)
- [Impact Particles \& Surface Normals](#impact-particles--surface-normals)
  - [Impact](#impact-124)
  - [Info](#info-104)
- [Play Time Tracker](#play-time-tracker)
  - [Impact](#impact-125)
  - [Info](#info-105)
- [Main Menu Changes](#main-menu-changes)
  - [Impact](#impact-126)
  - [Info](#info-106)
    - [Main menu post effect shaders](#main-menu-post-effect-shaders)
    - [Main menu customization](#main-menu-customization)
- [Polished pre-menu](#polished-pre-menu)
  - [Impact](#impact-127)
  - [Info](#info-107)
    - [Font customization](#font-customization)
    - [Continue prompt](#continue-prompt)
- [Project Auto-saves](#project-auto-saves)
  - [Impact](#impact-128)
  - [Info](#info-108)
    - [Usage](#usage)
- [Updated Entity Visibility Toggles](#updated-entity-visibility-toggles)
  - [Impact](#impact-129)
  - [Info](#info-109)
- [Entity Widgets Visibility Toggle](#entity-widgets-visibility-toggle)
  - [Impact](#impact-130)
  - [Info](#info-110)
- [Shared Editor Settings](#shared-editor-settings)
  - [Impact](#impact-131)
- [Editor Personalization Options Tab](#editor-personalization-options-tab)
  - [Impact](#impact-132)
- [Billboards Snap Up](#billboards-snap-up)
  - [Impact](#impact-133)
  - [Info](#info-111)
- [Light Flicker Synchronization](#light-flicker-synchronization)
  - [Impact](#impact-134)
  - [Info](#info-112)
    - [Notes](#notes-3)
- [Removed Linear Falloff Map Dependency](#removed-linear-falloff-map-dependency)
  - [Impact](#impact-135)
  - [Info](#info-113)
- [Dynamic Sensitivity for Scale Tool](#dynamic-sensitivity-for-scale-tool)
  - [Impact](#impact-136)
- [GUI Changes](#gui-changes)
  - [Impact](#impact-137)
  - [Info](#info-114)
    - [Removed '...selected' icon graphic dependency](#removed-selected-icon-graphic-dependency)
    - [Invertable graphics](#invertable-graphics)
    - [Skin-specific graphics](#skin-specific-graphics)
    - [Optional native operating system cursors](#optional-native-operating-system-cursors)
      - [Used operating system cursor types](#used-operating-system-cursor-types)
    - [Additional attributes](#additional-attributes)
    - [Anchored tooltips](#anchored-tooltips)
    - [Custom Skins](#custom-skins)
- [New Script Functions Names List](#new-script-functions-names-list)
- [Table of Contents](#table-of-contents)
