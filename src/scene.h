#pragma once
#include <vector>
struct polygon
{
	std::vector<std::pair<float,float>> points;
};

std::vector<polygon> polygons;

struct segment2d{
	uint32_t id;
	float start[2];
	float end[2];
};

std::vector<segment2d> segments;

float vertices[14][2]={
	{400,300},{150,420},{700,500},
	{600,600},{250,520},{515,550},
	{150,120},{350,220},{315,250},{315,120},
	{1050,420},{1050,820},{1275,820},{1275,420},
};

int indices[4][2] = {{0,3},{3,6},{6,10},{10,14}};


inline void build_segments()
{

	std::vector<polygon>  polygons; 

	for (int i = 0; i < 4;i++){
		polygon p;
		for (int j = indices[i][0]; j < indices[i][1];j++){
			p.points.push_back(std::make_pair(vertices[j][0],vertices[j][1]));
		}
		polygons.push_back(p);
	}



	//polygon p0 = { .points = v0[3][2] };
	//polygon p1 = { .points = { {100,100},{150,220},{315,250} } };
	
	//polygon p2 = { .points = { {150,120},{150,220},{315,250},{315,120} } };




	segments.reserve(1000);
	uint32_t id = 0;
	for (auto p = polygons.begin(); p != polygons.end();p++)
	{

		for (auto pts = p->points.begin(); pts!= p->points.end()-1;pts++){

			auto next = pts+1;
			segment2d s ={
				.id = id,
				.start = { pts->first,pts->second},
				.end = {next->first,next->second}
			};
			segments.push_back(s);
		}
		// close polygon
		segments.push_back({
			.id = id,
			.start = {(p->points.end()-1)->first,(p->points.end()-1)->second}, 
			.end = {p->points.begin()->first,p->points.begin()->second}});
		id++;
	}

}
