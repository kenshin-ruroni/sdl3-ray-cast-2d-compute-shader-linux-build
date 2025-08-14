#pragma once

#include "SDL3/SDL.h"

extern  SDL_GPUComputePipeline* compute_initialize_pipeline;
extern SDL_GPUComputePipeline* compute_ray_cast_2d_pipeline;
extern SDL_GPUComputePipeline* compute_combine_images_pipeline;

extern SDL_GPUTexture* image_texture;
extern SDL_GPUSampler* image_sampler;

extern SDL_GPUTexture* write_texture;

extern SDL_GPUBuffer * segments_compute_buffer;
extern SDL_GPUBuffer * segfloat4_compute_buffer;

extern float mouse_position[2];

float teinte[4] = {1,1.0,1.0,1};
float glyphs_color[4] = {1,1.0,1.0,1};


	float u[8] =
	{
		teinte[0],teinte[1],teinte[2],teinte[3],
		mouse_position[0],mouse_position[1],0,0
	};

 inline void process_raycast_compute_pass(uint32_t &w,uint32_t &h,SDL_GPUCommandBuffer* cmdbuf){

	 SDL_GPUStorageTextureReadWriteBinding compute_raycast_textures_bindings[] =
	 {
		{
			  .texture = write_texture,
			  .cycle = false
		 },
		{
			  .texture = image_texture,
			  .cycle = false
		 }
	 };

	 SDL_GPUStorageBufferReadWriteBinding compute_raycast_buffers_bindings[] =
	 {
		 		 {
				 .buffer = segfloat4_compute_buffer
		 		},
				{
				 .buffer = segments_compute_buffer
		 		}
	 };

	      SDL_GPUComputePass* computePass = SDL_BeginGPUComputePass(
	          cmdbuf,
			  compute_raycast_textures_bindings,
	          2,
			  compute_raycast_buffers_bindings,
	          2
	      );

	      SDL_BindGPUComputePipeline(computePass, compute_ray_cast_2d_pipeline);

	      SDL_GPUBuffer *gpu_buffers[] = {
				segfloat4_compute_buffer,
	    		segments_compute_buffer
	      };

	      SDL_BindGPUComputeStorageBuffers(
	      			computePass,
	      			0,
					gpu_buffers
	      			,
	      			2
	      		);

	      const char *error=SDL_GetError();
	      if( error != NULL && strlen(error) > 0){
	    	  printf("%s \n",error);
	      }

	      SDL_GPUTextureSamplerBinding sampler_bindings[] =
	      {
	 		 {
	 			 .texture = image_texture,
	 			 .sampler = image_sampler
	 		 }
	      };
	      SDL_BindGPUComputeSamplers(
	                 computePass,
	                 0,
	 				sampler_bindings,
	                 1);

	      SDL_GPUTexture *textures[]=
	      {
	     		 write_texture,
	 			 image_texture
	      };
	      SDL_BindGPUComputeStorageTextures(
	      			computePass,
	      			0,
	 				textures,
	      			2
	      		);
	      {
	      const char *error=SDL_GetError();
	      	      if( error != NULL && strlen(error) > 0){
	      	    	  printf("%s \n",error);
	      	      }
	      }
	      memcpy(u,teinte,4*sizeof(float));
	      memcpy(u+4,mouse_position,2*sizeof(float));
	      SDL_PushGPUComputeUniformData(cmdbuf, 0, u, sizeof(float)*8);
	      SDL_DispatchGPUCompute(computePass, w/8 ,h/8, 1);

	      SDL_EndGPUComputePass(computePass);


 }
