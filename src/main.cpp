//============================================================================
// Name        : sdl3-basic-computer-linux-build.cpp
// Author      : 
// Version     :
// Copyright   : Your copyright notice
// Description : Hello World in C++, Ansi-style
//============================================================================
#include <chrono>
#include <iostream>
// Library effective with Linux
#include <unistd.h>
#include "SDL3/SDL.h"

#include "scene.h"

#include "SDL3_helper_functions.h"

#include "compute_shaders_passes.h"




 SDL_GPUComputePipeline* compute_ray_cast_2d_pipeline;


 SDL_GPUTexture* image_texture;
 SDL_GPUSampler* image_sampler;

 SDL_GPUTexture* write_texture;

SDL_GPUBuffer * segfloat4_compute_buffer;
 SDL_GPUBuffer * segments_compute_buffer;

 float mouse_position[2];

 inline int render(Context* context)
 {

	SDL_GetMouseState(&mouse_position[0],&mouse_position[1]);

     SDL_GPUCommandBuffer* cmdbuf = SDL_AcquireGPUCommandBuffer(context->device);
     if (cmdbuf == NULL)
     {
         SDL_Log("AcquireGPUCommandBuffer failed: %s", SDL_GetError());
         return -1;
     }

     SDL_GPUTexture* swapchainTexture;
     Uint32 w, h;
     if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, context->window, &swapchainTexture, &w, &h)) {
         SDL_Log("WaitAndAcquireGPUSwapchainTexture failed: %s", SDL_GetError());
         return -1;
     }

     if (swapchainTexture != NULL)
     {

    	 // first pass initialize texture where we render matrix rain
    	 //
    	 process_raycast_compute_pass( w,h,cmdbuf);


         SDL_GPUBlitRegion gpu_blit_source={
        		 .texture = write_texture,
                 .w = w,
                 .h = h
         };
         SDL_GPUBlitRegion gpu_blit_destination={
        		 .texture = swapchainTexture,
        		 .w = w,
        		 .h = h
         };
         SDL_GPUBlitInfo gpu_blit_info = {
                 .source = gpu_blit_source,
                 .destination = gpu_blit_destination,
                 .load_op = SDL_GPU_LOADOP_DONT_CARE,
                 .filter = SDL_GPU_FILTER_LINEAR
             };

         SDL_BlitGPUTexture(
             cmdbuf,
             &gpu_blit_info
         );
     }

	 SDL_SubmitGPUCommandBuffer(cmdbuf);

     return 0;
 }



int main() {

setenv("SDL_VIDEODRIVER", "x11", 1);

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
			SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
			return 1;
	}

	printf(" SDL version %i  %i\n",SDL_GetVersion(),SDL_VERSION);

	Context context = { 0 };
	Uint32 w = 1800,h = w*(1080./1920.);
	int r = SDL_gpu_create_context(w,h,&context,SDL_WINDOW_RESIZABLE | SDL_WINDOW_MOUSE_CAPTURE,"SdL gPu RaYcAsT 2d");



	int number_of_drivers = SDL_GetNumGPUDrivers();

	build_segments();

	teinte[3] = segments.size();

	for (int i = 0; i < number_of_drivers;i++){
		printf("found gpu driver '%s' \n",SDL_GetGPUDriver(i));
	}
	printf(" gpu driver name from gpu device '%s' \n",SDL_GetGPUDeviceDriver(context.device));


	SDL_AddEventWatch(AppLifecycleWatcher, NULL);

	if ( r != 0 ){
		exit(-1);
	}
	// Load the image
	SDL_Surface *imageData = SDL_gpu_load_image(".","crysis-2.jpg", 4);
	if (imageData == NULL)
	{
		SDL_Log("Could not load image data!");
		return -1;
	}

	if ( (Uint32)imageData->w != w && (Uint32)imageData->h != h){
		imageData = SDL_ScaleSurface(imageData,w,h,SDL_SCALEMODE_LINEAR);
		IMG_SaveJPG(imageData,"./rescaled_crysis-2.jpg",100);
	}

	// create texture for image
	const SDL_GPUTextureCreateInfo image_texture_info =
		{
			.type = SDL_GPU_TEXTURETYPE_2D,
			.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
			.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_SIMULTANEOUS_READ_WRITE,
			.width = (Uint32) imageData->w,
			.height = (Uint32) imageData->h,
			.layer_count_or_depth = 1,
			.num_levels = 1,
			.sample_count  = SDL_GPU_SAMPLECOUNT_1
		};

		image_texture = SDL_CreateGPUTexture(context.device, &image_texture_info);

		SDL_SetGPUTextureName(
			context.device,
			image_texture,
			"texture image"
		);

		SDL_GPUSamplerCreateInfo image_sampler_info =
		{
			.min_filter = SDL_GPU_FILTER_LINEAR,
			.mag_filter = SDL_GPU_FILTER_LINEAR,
			.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
			.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
			.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
			.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
		};
		image_sampler = SDL_CreateGPUSampler(context.device, &image_sampler_info);

	    // Set up texture data in order to transfer it to GPU device
		SDL_GPUTransferBufferCreateInfo texture_image_transfer_buffer_info =
		{
			.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
			.size = (Uint32) imageData->w * imageData->h * 4,
			.props = 0
		};
		SDL_GPUTransferBuffer* texture_image_transfer_buffer = SDL_CreateGPUTransferBuffer(
			context.device,
			&texture_image_transfer_buffer_info
		);

		SDL_gpu_copy_data_to_gpu_vram((size_t) imageData->w * imageData->h * 4,(void *)imageData->pixels,&context,texture_image_transfer_buffer);


		// Upload the image data to the GPU resources
		SDL_GPUCommandBuffer* uploadCmdBuf = SDL_AcquireGPUCommandBuffer(context.device);
		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(uploadCmdBuf);

		SDL_gpu_upload_gpu_texture_to_gpu(copyPass,1,imageData->w,imageData->h,image_texture,texture_image_transfer_buffer);

		// upload glyphs and symbols to GPU device

		// upload segments to GPU VRAM
		auto data =segments.data();
		size_t number_of_floats = segments.size()*4;
		float floats4[number_of_floats];
		size_t k = 0;
		for (auto i=segments.begin();i != segments.end();i++){
			floats4[k++]= i->start[0];
			floats4[k++]= i->start[1];
			floats4[k++]= i->end[0];
			floats4[k++]= i->end[1];
		}
		segfloat4_compute_buffer = SDL_gpu_create_gpu_buffer<float>(number_of_floats,&context,SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ);
		SDL_GPUTransferBuffer *floats4_gpu_transfer_buffer = SDL_gpu_acquire_gpu_transfer_buffer<float>(number_of_floats*sizeof(float),&context);
		// Transfer the data
		SDL_gpu_copy_data_to_gpu_vram(number_of_floats*sizeof(float),(void *)floats4,&context,floats4_gpu_transfer_buffer);
		SDL_gpu_upload_gpu_buffer(copyPass,number_of_floats*sizeof(float),segfloat4_compute_buffer,floats4_gpu_transfer_buffer);


		size_t segments_buffer_size_in_bytes = segments.size() * sizeof(segment2d);
		segments_compute_buffer = SDL_gpu_create_gpu_buffer<segment2d>(segments.size() ,&context,SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ);
		SDL_GPUTransferBuffer *segments_gpu_transfer_buffer = SDL_gpu_acquire_gpu_transfer_buffer<segment2d>(segments_buffer_size_in_bytes,&context);
		// Transfer the data
		segment2d s[segments.size()];
		memcpy(s,segments.data(),segments_buffer_size_in_bytes);
		SDL_gpu_copy_data_to_gpu_vram(segments_buffer_size_in_bytes,(void *)s,&context,segments_gpu_transfer_buffer);
		SDL_gpu_upload_gpu_buffer(copyPass,segments_buffer_size_in_bytes,segments_compute_buffer,segments_gpu_transfer_buffer);

		SDL_EndGPUCopyPass(copyPass);
		SDL_SubmitGPUCommandBuffer(uploadCmdBuf);
		SDL_DestroySurface(imageData);
		SDL_ReleaseGPUTransferBuffer(context.device, texture_image_transfer_buffer);
		SDL_ReleaseGPUTransferBuffer(context.device, segments_gpu_transfer_buffer);

	/*
	 *  write_texture will be used to blit with swapChainTexture
	 *  so it needs the  SDL_GPU_TEXTUREUSAGE_SAMPLER usage flag
	 */
	const SDL_GPUTextureCreateInfo write_texture_info =
		{
			.type = SDL_GPU_TEXTURETYPE_2D,
			.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
			.usage =  SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_SIMULTANEOUS_READ_WRITE,
			.width = w,
			.height = h,
			.layer_count_or_depth =1,
			.num_levels = 1,
			.sample_count  = SDL_GPU_SAMPLECOUNT_1
		};

    write_texture = SDL_CreateGPUTexture(context.device, &write_texture_info);

    // create first compute shader pass
    SDL_GPUComputePipelineCreateInfo compute_ray_cast_2d_pipeline_info={};

    compute_ray_cast_2d_pipeline_info.num_samplers = 1;
    compute_ray_cast_2d_pipeline_info.num_readonly_storage_textures = 1;
    compute_ray_cast_2d_pipeline_info.num_readwrite_storage_textures = 1;
    compute_ray_cast_2d_pipeline_info.num_readonly_storage_buffers = 2;
    compute_ray_cast_2d_pipeline_info.num_uniform_buffers = 1;
    compute_ray_cast_2d_pipeline_info.threadcount_x = 8,
    compute_ray_cast_2d_pipeline_info.threadcount_y = 8,
	compute_ray_cast_2d_pipeline_info.threadcount_z = 1,


    compute_ray_cast_2d_pipeline = SDL_gpu_create_compute_pipeline_from_shader(
    	".",
        context.device,
        "cs_ray_cast_2d.comp",
        &compute_ray_cast_2d_pipeline_info,
		true,SHADER_COMPILE_STAGE::COMPUTE,SHADER_COMPILE_LANG::HLSL
    );

	bool quit = false;

	while(!quit){
		SDL_Event evt;
		while (SDL_PollEvent(&evt))
		{
			if (evt.type == SDL_EVENT_QUIT)
			{
				quit = true;
			}
			/*if (evt.type == SDL_EVENT_KEY_DOWN)
			{
				update = false;
			}

			if (evt.type == SDL_EVENT_KEY_UP)
			{
				update = true;
			}*/

		}

		render(&context);
		//auto start = std::chrono::high_resolution_clock::now();

		//auto end = std::chrono::high_resolution_clock::now();
		//auto elapsed_time = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
		//auto fps =1e6/ elapsed_time.count();
		//printf("fps %f elapsed time %u \n",fps,elapsed_time.count());
	}

}

